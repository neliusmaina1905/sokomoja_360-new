// pages/api/auth/upload-verification.js

import { tmpdir } from 'os'
import fs from 'fs'
import path from 'path'
import { IncomingForm } from 'formidable-serverless'
import { S3Client, PutObjectCommand } from '@aws-sdk/client-s3'

import { csrf }            from '@/lib/csrf'
import { getUserFromReq }  from '@/lib/auth'
import dbConnect           from '@/lib/db'
import User                from '@/models/User'
import AuditLog            from '@/models/AuditLog'   // ← import AuditLog

// Turn off Next’s built-in parser so Formidable can handle multipart
export const config = { api: { bodyParser: false } }

// configure S3 client for DO Spaces (or any S3-compatible host)
const s3 = new S3Client({
  region: process.env.AWS_REGION,
  endpoint: `https://${process.env.AWS_REGION}.digitaloceanspaces.com`,
  credentials: {
    accessKeyId:     process.env.AWS_ACCESS_KEY_ID,
    secretAccessKey: process.env.AWS_SECRET_ACCESS_KEY,
  },
  forcePathStyle: false,
})

export default async function handler(req, res) {
  // 1) CSRF  
  await csrf(req, res)

  // 2) Only POST
  if (req.method !== 'POST') {
    res.setHeader('Allow', ['POST'])
    return res.status(405).json({ message: `Method ${req.method} Not Allowed` })
  }

  // 3) Auth
  const user = await getUserFromReq(req, res)
  if (!user || user.role !== 'seller') {
    return res.status(403).json({ message: 'Forbidden: Sellers only' })
  }

  // 4) Parse multipart via Formidable
  const form = new IncomingForm({
    uploadDir:      tmpdir(),
    keepExtensions: true,
    multiples:      false,
  })

  let fields, files
  try {
    ;({ fields, files } = await new Promise((resolve, reject) =>
      form.parse(req, (err, fields, files) =>
        err ? reject(err) : resolve({ fields, files })
      )
    ))
  } catch (err) {
    console.error('Form parsing error:', err)
    return res.status(400).json({ message: 'Invalid form data' })
  }

  // 5) Extract docType/front/back
  const rawDocType = fields.docType
  const docType = Array.isArray(rawDocType)
    ? rawDocType[0]
    : typeof rawDocType === 'string'
      ? rawDocType
      : null

  let frontFile = Array.isArray(files.front) ? files.front[0] : files.front
  let backFile  = Array.isArray(files.back ) ? files.back[0]  : files.back

  const frontPath = frontFile?.filepath || frontFile?.path
  const backPath  = backFile?.filepath  || backFile?.path

  if (!docType || !frontPath || !backPath) {
    return res.status(400).json({
      message: 'Document type, front & back files are all required.'
    })
  }

  // 6) Upload helper
  const uploadFile = async (localPath, key, contentType) => {
    const body = fs.createReadStream(localPath)
    await s3.send(new PutObjectCommand({
      Bucket:      process.env.S3_BUCKET,
      Key:         key,
      Body:        body,
      ACL:         'public-read',
      ContentType: contentType || 'application/octet-stream',
    }))
  }

  const frontKey = `uploads/${user._id}/verifications/${path.basename(frontPath)}`
  const backKey  = `uploads/${user._id}/verifications/${path.basename(backPath)}`

  try {
    await uploadFile(frontPath, frontKey, frontFile.mimetype)
    await uploadFile(backPath,  backKey,  backFile.mimetype)
  } catch (err) {
    console.error('S3 upload error:', err)
    return res.status(500).json({ message: 'S3 upload failed' })
  }

  // 7) Build public URLs
  const base     = `https://${process.env.S3_BUCKET}.${process.env.AWS_REGION}.digitaloceanspaces.com`
  const frontUrl = `${base}/${frontKey}`
  const backUrl  = `${base}/${backKey}`

  // 8) Save to user profile
  try {
    await dbConnect()
    await User.findByIdAndUpdate(user._id, {
      verification: {
        status:      'pending',
        docType,
        frontUrl,
        backUrl,
        submittedAt: new Date(),
      },
    })
  } catch (err) {
    console.error('DB error:', err)
    return res.status(500).json({ message: 'Failed to save verification info.' })
  }

  // 9) Log the verification submission
  try {
    await AuditLog.create({
      actor:      user._id,
      action:     'VERIFICATION_SUBMITTED',
      targetId:   user._id,
      occurredAt: new Date(),
      details:    { email: user.email, name: user.fullName, docType }
    })
  } catch (logErr) {
    console.error('Failed to log verification submission:', logErr)
  }

  // 10) Respond success
  return res.status(200).json({ message: 'Verification documents submitted.' })
}
