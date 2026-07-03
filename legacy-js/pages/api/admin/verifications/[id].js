// pages/api/admin/verifications/[id].js

import dbConnect          from '@/lib/db'
import User               from '@/models/User'
import AuditLog           from '@/models/AuditLog'
import nodemailer         from 'nodemailer'
import { getUserFromReq } from '@/lib/auth'

const transporter = nodemailer.createTransport({
  host:   process.env.SMTP_HOST,
  port:   parseInt(process.env.SMTP_PORT, 10),
  secure: process.env.SMTP_SECURE === 'true',
  auth: {
    user: process.env.SMTP_USER,
    pass: process.env.SMTP_PASS,
  },
})

async function sendStatusEmail(to, name, status) {
  let subject, text
  if (status === 'approved') {
    subject = 'Your SokoMoja seller account is now verified'
    text    = `Hi ${name},\n\nGreat news—you’re now a verified seller on SokoMoja! You can start listing immediately.\n\nCheers,\n– The SokoMoja Team`
  } else if (status === 'rejected') {
    subject = 'Your SokoMoja seller verification was not approved'
    text    = `Hi ${name},\n\nThank you for submitting your verification documents. Unfortunately, we were unable to approve them at this time. Please log in to your seller dashboard to see reviewer notes and next steps.\n\n– The SokoMoja Team`
  } else {
    return
  }

  await transporter.sendMail({
    from:    process.env.FROM_EMAIL,
    to,
    subject,
    text,
  })
}

export default async function handler(req, res) {
  // 1) Only allow PUT
  if (req.method !== 'PUT') {
    res.setHeader('Allow', ['PUT'])
    return res.status(405).json({ message: `Method ${req.method} Not Allowed` })
  }

  // 2) Admin guard
  const admin = await getUserFromReq(req, res)
  if (!admin || admin.role !== 'admin') {
    return res.status(403).json({ message: 'Forbidden: Admins only' })
  }

  // 3) Connect DB
  await dbConnect()

  const { id } = req.query
  const { status, reviewerNotes } = req.body

  if (!['approved','rejected'].includes(status)) {
    return res.status(400).json({ message: 'Invalid status' })
  }

  try {
    // 4) Update verification subdocument
    const updateFields = {
      'verification.status':      status,
      'verification.reviewedAt':  new Date(),
      'verification.reviewerNotes': reviewerNotes || '',
    }
    const user = await User.findByIdAndUpdate(id, updateFields, { new: true })
    if (!user) {
      return res.status(404).json({ message: 'User not found' })
    }

    // 5) Send notification email (don’t block on failure)
    try {
      await sendStatusEmail(user.email, user.fullName, status)
    } catch (emailErr) {
      console.error('Failed to send verification email:', emailErr)
    }

    // 6) Audit‐log the action
    await AuditLog.create({
      actor:      admin._id,
      action:     'REVIEW_VERIFICATION',
      targetId:   id,
      occurredAt: new Date(),
      details:    {
        status,
        reviewerNotes: reviewerNotes || '',
        ip: req.headers['x-forwarded-for'] || req.socket.remoteAddress
      }
    })

    // 7) Respond success
    return res.status(200).json({ success: true })
  } catch (err) {
    console.error('Verification review error:', err)
    return res.status(500).json({ message: 'Internal Server Error' })
  }
}
