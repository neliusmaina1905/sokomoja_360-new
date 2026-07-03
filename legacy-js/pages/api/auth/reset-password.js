// pages/api/auth/reset-password.js

import cookieParser from 'cookie-parser'
import { csrf }       from '@/lib/csrf'
import { rateLimit }  from '@/lib/rateLimit'
import dbConnect      from '@/lib/db'
import User           from '@/models/User'
import AuditLog       from '@/models/AuditLog'  // ← import AuditLog
import bcrypt         from 'bcryptjs'

export const config = { api: { bodyParser: true } }

// small helper to run a single middleware
function runMiddleware(req, res, fn) {
  return new Promise((resolve, reject) => {
    fn(req, res, (result) => {
      if (result instanceof Error) return reject(result)
      return resolve(result)
    })
  })
}

// 1) Rate-limit: max 5 resets per IP per 15 minutes
const limiter = rateLimit({
  interval:               15 * 60 * 1000, // 15 minutes
  uniqueTokenPerInterval: 500,
})

export default async function handler(req, res) {
  // 2) Parse cookies (so csurf can read its token cookie)
  await runMiddleware(req, res, cookieParser())

  // 3) CSRF protection
  await csrf(req, res)

  // 4) Throttle by IP
  try {
    const ip = req.headers['x-forwarded-for'] || req.socket.remoteAddress
    await limiter.check(res, 5, ip)
  } catch (err) {
    return res.status(err.status).json({ message: err.message })
  }

  // 5) Only POST allowed
  if (req.method !== 'POST') {
    res.setHeader('Allow', ['POST'])
    return res.status(405).json({ message: 'Method not allowed' })
  }

  // 6) Validate input
  const { token, password } = req.body
  if (!token || !password) {
    return res
      .status(400)
      .json({ message: 'Both token and new password are required.' })
  }

  // 7) Find user by valid reset token
  await dbConnect()
  const user = await User.findOne({
    resetToken:       token,
    resetTokenExpiry: { $gt: Date.now() },
  })
  if (!user) {
    return res.status(400).json({ message: 'Invalid or expired token' })
  }

  // 8) Hash new password and clear reset token
  user.password         = await bcrypt.hash(password, 10)
  user.resetToken       = null
  user.resetTokenExpiry = null
  await user.save()

  // 9) Log the password reset event
  try {
    await AuditLog.create({
      actor:      user._id,
      action:     'USER_PASSWORD_RESET',
      occurredAt: new Date(),
      details:    { email: user.email, name: user.fullName, role: user.role }
    })
  } catch (logErr) {
    console.error('Failed to log password reset:', logErr)
  }

  // 10) Respond success
  return res.status(200).json({ message: 'Password updated successfully' })
}
