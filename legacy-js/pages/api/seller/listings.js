// pages/api/seller/listings.js

import fs from 'fs'
import { S3Client, PutObjectCommand } from '@aws-sdk/client-s3'
import { IncomingForm }               from 'formidable-serverless'
import dbConnect                      from '@/lib/db'
import Listing                        from '@/models/Listing'
import { getUserFromReq }             from '@/lib/auth'

// Disable built-in body parsing so we can handle multipart & JSON ourselves
export const config = { api: { bodyParser: false } }

// Initialize DigitalOcean Spaces client
const s3 = new S3Client({
  region:   process.env.SPACES_REGION,
  endpoint: `https://${process.env.SPACES_REGION}.digitaloceanspaces.com`,
  credentials: {
    accessKeyId:     process.env.DO_SPACES_KEY,
    secretAccessKey: process.env.DO_SPACES_SECRET,
  },
})

async function uploadToSpace(file, userId) {
  const stream = fs.createReadStream(file.filepath)
  const key    = `uploads/${userId}/${Date.now()}-${file.originalFilename}`

  await s3.send(new PutObjectCommand({
    Bucket:      process.env.SPACES_BUCKET,
    Key:         key,
    Body:        stream,
    ACL:         'public-read',
    ContentType: file.mimetype,
  }))

  // Return the *permanent* public URL (no presigned querystring)
  return `https://${process.env.SPACES_BUCKET}.${process.env.SPACES_REGION}.digitaloceanspaces.com/${key}`
}

export default async function handler(req, res) {
  if (!['GET','POST','PUT'].includes(req.method)) {
    res.setHeader('Allow', ['GET','POST','PUT'])
    return res.status(405).end(`Method ${req.method} Not Allowed`)
  }

  // Authenticate & ensure seller
  const user = await getUserFromReq(req, res)
  if (!user || user.role !== 'seller') {
    return res.status(403).json({ message: 'Forbidden: Sellers only' })
  }

  await dbConnect()

  // ── GET: return this seller’s listings ───────────────────────
  if (req.method === 'GET') {
    const listings = await Listing.find({ seller: user._id }).lean()
    return res.status(200).json({ listings })
  }

  // ── POST: create new listing (JSON or multipart) ─────────────
  if (req.method === 'POST') {
    // 1) Figure out whether it's JSON or multipart
    const contentType = (req.headers['content-type'] || '').toLowerCase()
    let fields = {}, files = {}

    if (contentType.startsWith('multipart/')) {
      const form = new IncomingForm({ multiples: true })
      const parsed = await new Promise((resolve, reject) =>
        form.parse(req, (err, flds, fls) =>
          err ? reject(err) : resolve({ fields: flds, files: fls })
        )
      )
      fields = parsed.fields
      files  = parsed.files
    } else {
      const raw = await new Promise(r => {
        let buf = ''
        req.on('data', c => buf += c)
        req.on('end', () => r(buf))
      })
      fields = JSON.parse(raw)
      files  = {}
    }

    // 2) Destructure + validate
    const {
      title, description,
      minPrice, maxPrice,
      categoryGroup, category,
      subcategory = '', subsubcategory = '',
      county, constituency, ward, nearbyTown = '',
      images: jsonImages = [], videos: jsonVideos = [],
    } = fields

    const pMin = parseFloat(minPrice)
    const pMax = parseFloat(maxPrice)
    if (
      !title || !description ||
      !categoryGroup || !category ||
      isNaN(pMin) || isNaN(pMax) || pMin < 0 || pMax < pMin ||
      !county || !constituency || !ward
    ) {
      return res.status(400).json({ message: 'Missing or invalid required fields' })
    }

    // 3) Start with any URLs passed by JSON
    let images = Array.isArray(jsonImages) ? jsonImages : []
    let videos = Array.isArray(jsonVideos) ? jsonVideos : []

    // 4) If multipart, upload each file and push its public URL
    if (files.images) {
      const arr = Array.isArray(files.images) ? files.images : [files.images]
      for (const img of arr) {
        const url = await uploadToSpace(img, user._id)
        images.push(url)  // already public URL with no querystring
      }
    }
    if (files.videos) {
      const arr = Array.isArray(files.videos) ? files.videos : [files.videos]
      for (const vid of arr) {
        const url = await uploadToSpace(vid, user._id)
        videos.push(url)
      }
    }

    // 5) Persist
    const listing = await Listing.create({
      seller:         user._id,
      title,
      description,
      categoryGroup,
      category,
      subcategory,
      subsubcategory,
      price:          pMin,
      priceMin:       pMin,
      priceMax:       pMax,
      location:       { county, constituency, ward, town: nearbyTown },
      images,
      videos,
      status:         'pending',
      previousStatus: null,
      views:          0,
    })

    return res.status(201).json(listing)
  }

  // ── PUT: (unchanged update logic) ────────────────────────────
  if (req.method === 'PUT') {
    // …your existing code…
  }
}
