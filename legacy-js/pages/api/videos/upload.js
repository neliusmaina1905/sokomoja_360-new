// pages/api/videos/upload.js

import nextConnect from 'next-connect'
import formidable from 'formidable'
import fs from 'fs'
import dbConnect from '@/lib/db'
import Video from '@/models/Video'
import { S3Client, PutObjectCommand } from '@aws-sdk/client-s3'

// Disable Next.js built-in body parser so formidable can work
export const config = {
  api: {
    bodyParser: false,
  },
}

const s3 = new S3Client({
  region: process.env.DO_SPACE_REGION,
  endpoint: `https://${process.env.DO_SPACE_REGION}.digitaloceanspaces.com`,
  credentials: {
    accessKeyId: process.env.DO_SPACE_KEY,
    secretAccessKey: process.env.DO_SPACE_SECRET,
  },
})

const handler = nextConnect()

// Connect to Mongo before handling any request
handler.use(async (req, res, next) => {
  await dbConnect()
  next()
})

handler.post((req, res) => {
  const form = new formidable.IncomingForm()
  form.parse(req, async (err, fields, files) => {
    if (err) return res.status(400).json({ error: 'Form parse error' })

    try {
      const { description = '', tags = '' } = fields
      const file = files.video
      if (!file) return res.status(400).json({ error: 'No video file uploaded' })

      // Read file into buffer
      const buffer = fs.readFileSync(file.filepath)
      const key = `videos/${Date.now()}_${file.originalFilename}`

      // Upload to DO Spaces
      await s3.send(
        new PutObjectCommand({
          Bucket: process.env.DO_SPACE_BUCKET,
          Key: key,
          Body: buffer,
          ACL: 'public-read',
          ContentType: file.mimetype,
        })
      )

      const videoUrl = `https://${process.env.DO_SPACE_BUCKET}.${process.env.DO_SPACE_REGION}.digitaloceanspaces.com/${key}`

      // Create Video record
      const newVideo = await Video.create({
        creatorHandle: 'anonymous',      // TODO: replace with actual user from session
        videoUrl,
        description,
        tags: tags.split(',').map((t) => t.trim()).filter(Boolean),
      })

      return res.status(201).json({ data: newVideo })
    } catch (uploadErr) {
      console.error('Upload error:', uploadErr)
      return res.status(500).json({ error: 'Server error during upload' })
    }
  })
})

export default handler
