// pages/api/verify-documents.js

import fs from 'fs'
import path from 'path'
import jwt from 'jsonwebtoken'
import { parse } from 'cookie'
import dbConnect from '@/lib/db'
import User from '@/models/User'

// Disable Next.js default body parser so Formidable can handle multipart
export const config = {
  api: { bodyParser: false },
}

// ── File‐validation constants & helper ───────────────────────────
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
    throw new Error(`File too large: ${(file.size/1024/1024).toFixed(1)}MB exceeds 10MB`)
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

// ── Handler ───────────────────────────────────────────────────────
export default async function handler(req, res) {
  if (req.method !== 'POST') {
    res.setHeader('Allow', ['POST'])
    return res.status(405).json({ message: 'Method not allowed' })
  }

  // 1) Authenticate via JWT in cookie
  const cookies = req.headers.cookie ? parse(req.headers.cookie) : {}
  const token   = cookies.token
  if (!token) return res.status(401).json({ message: 'Not authenticated' })

  let payload
  try {
    payload = jwt.verify(token, process.env.JWT_SECRET)
  } catch {
    return res.status(401).json({ message: 'Not authenticated' })
  }

  // 2) Dynamically import Formidable
  const formidableMod = await import('formidable')
  const { IncomingForm } = formidableMod.default || formidableMod

  // 3) Parse multipart form
  const form = new IncomingForm({ multiples: false, keepExtensions: true })
  let fields, files
  try {
    ;({ fields, files } = await new Promise((resolve, reject) =>
      form.parse(req, (err, flds, fls) =>
        err ? reject(err) : resolve({ fields: flds, files: fls })
      )
    ))
  } catch (err) {
    console.error('Form parse error:', err)
    return res.status(400).json({ message: 'Error parsing files.' })
  }

  // 4) Extract & validate presence
  const rawDocType = fields.docType
  const docType    = Array.isArray(rawDocType) ? rawDocType[0] : rawDocType
  const frontFile  = Array.isArray(files.front) ? files.front[0] : files.front
  const backFile   = Array.isArray(files.back)  ? files.back[0]  : files.back

  if (!docType || !frontFile || !backFile) {
    return res.status(400).json({ message: 'docType, front, and back are all required.' })
  }

  // 5) Server‐side file validation
  try {
    validateFile(frontFile)
    validateFile(backFile)
  } catch (validationErr) {
    return res.status(415).json({ message: validationErr.message })
  }

  // 6) Load the user and ensure they’re a seller
  await dbConnect()
  const user = await User.findById(payload.userId)
  if (!user || user.role !== 'seller') {
    return res.status(403).json({ message: 'Forbidden: Sellers only' })
  }

  // 7) Prepare upload directory
  const uploadDir = path.join(process.cwd(), 'public', 'uploads', payload.userId)
  if (!fs.existsSync(uploadDir)) fs.mkdirSync(uploadDir, { recursive: true })

  // 8) Figure out actual temp paths (Formidable v3/v4)
  const frontTemp = frontFile.filepath || frontFile.path
  const backTemp  = backFile.filepath  || backFile.path
  if (!frontTemp || !backTemp) {
    return res.status(500).json({ message: 'Uploaded file paths missing.' })
  }

  // 9) Move files into public
  const frontName = path.basename(frontTemp)
  const backName  = path.basename(backTemp)
  const frontDest = path.join(uploadDir, frontName)
  const backDest  = path.join(uploadDir, backName)

  try {
    fs.renameSync(frontTemp, frontDest)
    fs.renameSync(backTemp,  backDest)
  } catch (err) {
    console.error('File move error:', err)
    return res.status(500).json({ message: 'Error saving files.' })
  }

  // 10) Update verification sub‐doc and save
  user.verification = {
    status:      'pending',
    docType,
    frontUrl:    `/uploads/${payload.userId}/${frontName}`,
    backUrl:     `/uploads/${payload.userId}/${backName}`,
    submittedAt: new Date()
  }

  try {
    await user.save()
  } catch (err) {
    console.error('User save error:', err)
    return res.status(500).json({ message: 'Error updating user record.' })
  }

  // 11) All good
  return res.status(200).json({ message: 'Verification docs submitted.' })
}
