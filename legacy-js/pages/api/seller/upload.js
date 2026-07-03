// pages/api/seller/upload.js

import fs from 'fs'
import { S3Client, PutObjectCommand } from '@aws-sdk/client-s3'
import nextConnect from 'next-connect'
import dbConnect from '@/lib/db'
import mongoose from 'mongoose'

// 1) Disable Next.js body parsing so Formidable can handle multipart
export const config = {
  api: { bodyParser: false },
}

// 2) Initialize S3 client
const s3 = new S3Client({ region: process.env.AWS_REGION })

// 3) Seller model
const SellerSchema = new mongoose.Schema({
  fullName:     String,
  businessName: String,
  category:     String,
  county:       String,
  constituency: String,
  ward:         String,
  town:         String,
  idUrl:        String,
  licenseUrl:   String,
  verified:     { type: Boolean, default: false },
  createdAt:    { type: Date, default: Date.now },
})
const Seller =
  mongoose.models.Seller ||
  mongoose.model('Seller', SellerSchema)

// 4) File‐validation helper
const ALLOWED_MIME = {
  image: ['image/jpeg', 'image/png'],
  docs:  ['application/pdf'],
}
const ALLOWED_EXT = {
  image: ['jpg','jpeg','png'],
  docs:  ['pdf'],
}
const MAX_SIZE = 10 * 1024 * 1024  // 10 MB

function validateFile(file) {
  if (file.size > MAX_SIZE) {
    throw new Error(`File too large: ${(file.size / 1024 / 1024).toFixed(1)} MB (max 10 MB)`)
  }
  const allMimes = [...ALLOWED_MIME.image, ...ALLOWED_MIME.docs]
  if (!allMimes.includes(file.mimetype)) {
    throw new Error(`Unsupported MIME type: ${file.mimetype}`)
  }
  const ext = file.originalFilename.split('.').pop().toLowerCase()
  const allExts = [...ALLOWED_EXT.image, ...ALLOWED_EXT.docs]
  if (!allExts.includes(ext)) {
    throw new Error(`Unsupported file extension: .${ext}`)
  }
}

// 5) Build handler with next-connect
const handler = nextConnect({
  onError(error, req, res) {
    console.error('Upload error:', error)
    res.status(500).json({ message: `Upload error: ${error.message}` })
  },
  onNoMatch(req, res) {
    res.status(405).json({ message: 'Method not allowed' })
  },
})

handler.post(async (req, res) => {
  // 6) Dynamically import Formidable to avoid bundling Node core modules
  const formidableMod = await import('formidable')
  const { IncomingForm } = formidableMod.default || formidableMod

  // 7) Parse multipart/form-data
  const form = new IncomingForm()
  form.maxFileSize = MAX_SIZE

  form.parse(req, async (err, fields, files) => {
    if (err) {
      console.error('Form parse error:', err)
      return res.status(400).json({ message: err.message })
    }

    // 8) Must have at least an ID document
    const idFile = files.idFile?.[0]
    if (!idFile) {
      return res.status(400).json({ message: 'ID document is required' })
    }
    const licFile = files.licenseFile?.[0] || null

    // 9) Validate each uploaded file
    try {
      validateFile(idFile)
      if (licFile) validateFile(licFile)
    } catch (validationErr) {
      return res.status(415).json({ message: validationErr.message })
    }

    try {
      // 10) Upload to S3
      const uploadToS3 = async file => {
        const key = `sellers/${Date.now()}_${file.originalFilename}`
        await s3.send(new PutObjectCommand({
          Bucket:      process.env.S3_BUCKET,
          Key:         key,
          Body:        fs.createReadStream(file.filepath),
          ContentType: file.mimetype,
          ACL:         'public-read',
        }))
        return `https://${process.env.S3_BUCKET}.s3.${process.env.AWS_REGION}.amazonaws.com/${key}`
      }

      const idUrl      = await uploadToS3(idFile)
      const licenseUrl = licFile ? await uploadToS3(licFile) : ''

      // 11) Persist in Mongo
      await dbConnect()
      // TODO: look up actual seller by session userId
      let seller = await Seller.findOne().sort({ createdAt: -1 })
      if (!seller) {
        seller = await Seller.create({
          fullName:     fields.fullName,
          businessName: fields.businessName,
          category:     fields.category,
          county:       fields.county,
          constituency: fields.constituency,
          ward:         fields.ward,
          town:         fields.town,
          idUrl,
          licenseUrl,
          verified:     true,
        })
      } else {
        seller.idUrl      = idUrl
        seller.licenseUrl = licenseUrl
        seller.verified   = true
        await seller.save()
      }

      return res
        .status(200)
        .json({ message: 'Documents uploaded. You are now a Verified Seller!', seller })

    } catch (uploadErr) {
      console.error('S3 upload error:', uploadErr)
      return res.status(500).json({ message: 'Verification failed' })
    }
  })
})

export default handler
