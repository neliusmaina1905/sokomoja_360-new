// pages/api/your-upload-endpoint.js

import fs from 'fs'
import path from 'path'
import jwt from 'jsonwebtoken'
import { parse } from 'cookie'

export const config = {
  api: {
    bodyParser: false,
  },
}

const MAX_IMAGE_SIZE = 5 * 1024 * 1024  // 5MB
const MAX_VIDEO_SIZE = 25 * 1024 * 1024 // 25MB
const VALID_IMAGE_TYPES = ['image/jpeg', 'image/png', 'image/gif']
const VALID_VIDEO_TYPES = ['video/mp4', 'video/webm', 'video/ogg', 'video/quicktime']

export default async function handler(req, res) {
  if (req.method !== 'POST') {
    return res.status(405).json({ message: 'Method not allowed' })
  }

  // 1) Verify JWT token
  try {
    const cookies = parse(req.headers.cookie || '')
    const token   = cookies.token || ''
    if (!token) throw new Error('No token')
    jwt.verify(token, process.env.JWT_SECRET)
  } catch {
    return res.status(401).json({ message: 'Unauthorized' })
  }

  // 2) Ensure upload directory exists
  const uploadDir = path.join(process.cwd(), 'public', 'uploads')
  if (!fs.existsSync(uploadDir)) {
    fs.mkdirSync(uploadDir, { recursive: true })
  }

  // 3) Dynamically import Formidable
  const formidableMod = await import('formidable')
  const { IncomingForm } = formidableMod.default
    ? { IncomingForm: formidableMod.default.IncomingForm || formidableMod.default }
    : formidableMod

  // 4) Configure & parse incoming form
  const form = new IncomingForm({
    uploadDir,
    keepExtensions: true,
    multiples: true,
    maxFileSize: MAX_VIDEO_SIZE,
  })

  form.parse(req, async (err, fields, files) => {
    if (err) {
      console.error('Upload error:', err)
      return res.status(500).json({ message: 'File parsing failed' })
    }

    const allFiles = [].concat(files.images || [], files.videos || [])
    const validFiles = []

    for (const file of allFiles) {
      const { filepath, mimetype, originalFilename, size } = file

      const isImage = VALID_IMAGE_TYPES.includes(mimetype)
      const isVideo = VALID_VIDEO_TYPES.includes(mimetype)
      const isValidSize =
        (isImage && size <= MAX_IMAGE_SIZE) ||
        (isVideo && size <= MAX_VIDEO_SIZE)

      if (!isImage && !isVideo) {
        fs.unlinkSync(filepath)
        return res
          .status(400)
          .json({ message: `Unsupported file type: ${originalFilename}` })
      }

      if (!isValidSize) {
        fs.unlinkSync(filepath)
        return res
          .status(400)
          .json({ message: `${originalFilename} exceeds size limit` })
      }

      const filename = path.basename(filepath)
      validFiles.push(`/uploads/${filename}`)
    }

    return res.status(200).json({ files: validFiles })
  })
}
