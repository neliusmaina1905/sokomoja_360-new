// pages/api/admin/login.js

import { serialize }      from 'cookie'
import dbConnect          from '@/lib/db'
import AuditLog           from '@/models/AuditLog'

const ADMIN_PASSWORD = process.env.ADMIN_SECRET || 'changeme'

export default async function handler(req, res) {
  if (req.method !== 'POST') {
    res.setHeader('Allow', ['POST'])
    return res.status(405).json({ message: 'Method not allowed' })
  }

  const { password } = req.body
  if (password !== ADMIN_PASSWORD) {
    return res.status(401).json({ message: 'Unauthorized' })
  }

  // 1) Set secure admin cookie (expires in 1 day)
  const cookie = serialize('admin_token', 'verified', {
    httpOnly:  true,
    secure:    process.env.NODE_ENV === 'production',
    sameSite:  'strict',
    path:      '/',
    maxAge:    60 * 60 * 24, // 1 day
  })
  res.setHeader('Set-Cookie', cookie)

  // 2) Audit‐log the admin login
  try {
    await dbConnect()
    await AuditLog.create({
      actor:      null,  // login before identifying a user
      action:     'ADMIN_LOGIN',
      targetId:   null,
      occurredAt: new Date(),
      details:    { ip: req.headers['x-forwarded-for'] || req.socket.remoteAddress }
    })
  } catch (err) {
    console.error('Failed to audit admin login:', err)
    // don't block the login on audit failure
  }

  return res.status(200).json({ message: 'Login successful' })
}
