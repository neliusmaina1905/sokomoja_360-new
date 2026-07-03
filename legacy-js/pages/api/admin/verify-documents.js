// pages/api/admin/verify-documents.js

import fs from 'fs'
import path from 'path'
import dbConnect from '@/lib/db'
import User from '@/models/User'
import AuditLog from '@/models/AuditLog'
import { getUserFromReq } from '@/lib/auth'

// Disable Next.js body parsing so Formidable can handle multipart
export const config = {
  api: { bodyParser: false },
}

export default async function handler(req, res) {
  // Only POST allowed
  if (req.method !== 'POST') {
    res.setHeader('Allow', ['POST'])
    return res.status(405).json({ message: 'Method not allowed' })
  }

  // Authenticate & authorize admin
  const admin = await getUserFromReq(req, res)
  if (!admin || admin.role !== 'admin') {
    return res.status(403).json({ message: 'Forbidden: admins only' })
  }

  await dbConnect()

  // Prepare upload directory
  const uploadDir = path.join(process.cwd(), 'public', 'uploads')
  if (!fs.existsSync(uploadDir)) {
    fs.mkdirSync(uploadDir, { recursive: true })
  }

  // Dynamically import Formidable to avoid bundling Node core modules
  const formidableMod = await import('formidable')
  const formidable    = formidableMod.default || formidableMod

  // Configure and parse the incoming form
  const form = formidable({
    multiples: false,
    uploadDir,
    keepExtensions: true,
    maxFileSize: 5 * 1024 * 1024, // 5 MB per file
    filter: ({ mimetype }) => mimetype?.startsWith('image/'),
  })

  let fields, files
  try {
    ({ fields, files } = await new Promise((resolve, reject) => {
      form.parse(req, (err, flds, fls) =>
        err ? reject(err) : resolve({ fields: flds, files: fls })
      )
    }))
  } catch (err) {
    console.error('Form parse error:', err)
    return res.status(400).json({ message: err.message })
  }

  // Extract and validate inputs
  const { docType, userId } = fields
  const frontFile = Array.isArray(files.front) ? files.front[0] : files.front
  const backFile  = Array.isArray(files.back)  ? files.back[0]  : files.back

  if (!docType || !userId || !frontFile || !backFile) {
    return res
      .status(400)
      .json({ message: 'docType, userId, front and back images are required' })
  }

  // Build public URLs
  const frontUrl = `/uploads/${path.basename(frontFile.filepath)}`
  const backUrl  = `/uploads/${path.basename(backFile.filepath)}`

  // Update the user's verification sub‐document
  const user = await User.findById(userId)
  if (!user) {
    return res.status(404).json({ message: 'User not found' })
  }

  user.verification = {
    status:      'pending',
    docType,
    frontUrl,
    backUrl,
    submittedAt: new Date(),
  }
  await user.save()

  // Audit-log the action
  try {
    await AuditLog.create({
      actor:      admin._id,
      action:     'ADMIN_VERIFY_DOCUMENTS',
      targetId:   userId,
      occurredAt: new Date(),
      details:    {
        frontUrl,
        backUrl,
        ip: req.headers['x-forwarded-for'] || req.socket.remoteAddress,
      },
    })
  } catch (logErr) {
    console.error('AuditLog error:', logErr)
  }

  // Respond success
  return res.status(200).json({ message: 'Documents uploaded, verification pending.' })
}
