// pages/api/seller/get-upload-urls.js

import { S3Client, PutObjectCommand } from '@aws-sdk/client-s3'
import { getSignedUrl }              from '@aws-sdk/s3-request-presigner'
import { getUserFromReq }            from '@/lib/auth'

export const config = { api: { bodyParser: true } }  // ensure JSON body parsing

const s3 = new S3Client({
  region:   process.env.AWS_REGION,
  endpoint: `https://${process.env.AWS_REGION}.digitaloceanspaces.com`,
  credentials: {
    accessKeyId:     process.env.AWS_ACCESS_KEY_ID,
    secretAccessKey: process.env.AWS_SECRET_ACCESS_KEY,
  },
})

export default async function handler(req, res) {
  // 1) Only accept POST
  if (req.method !== 'POST') {
    res.setHeader('Allow', ['POST'])
    return res.status(405).json({ message: `Method ${req.method} Not Allowed` })
  }

  // 2) Authenticate seller
  const user = await getUserFromReq(req, res)
  if (!user || user.role !== 'seller') {
    return res.status(403).json({ message: 'Forbidden: Sellers only' })
  }

  // 3) Validate `files` payload
  const { files } = req.body
  if (!Array.isArray(files) || files.length === 0) {
    return res
      .status(400)
      .json({ message: '`files` must be a non-empty array of { name, type } objects' })
  }

  try {
    // 4) Generate signed upload URLs
    const uploadUrls = await Promise.all(
      files.map(async ({ name, type }) => {
        const key = `uploads/${user._id}/${Date.now()}-${name}`
        const cmd = new PutObjectCommand({
          Bucket:      process.env.S3_BUCKET,
          Key:         key,
          ContentType: type,
          ACL:         'public-read',
        })
        const url = await getSignedUrl(s3, cmd, { expiresIn: 60 })
        const publicUrl = `https://${process.env.S3_BUCKET}.${process.env.AWS_REGION}.digitaloceanspaces.com/${key}`
        return { name, url, publicUrl }
      })
    )

    // 5) Return them
    return res.status(200).json({ uploadUrls })

  } catch (err) {
    console.error('Error generating upload URLs:', err)
    return res.status(500).json({ message: 'Failed to generate upload URLs' })
  }
}
