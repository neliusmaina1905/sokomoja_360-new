// pages/api/auth/login.js

import Cors from 'cors'
import { csrf }      from '@/lib/csrf'
import { rateLimit } from '@/lib/rateLimit'
import dbConnect     from '@/lib/db'
import User          from '@/models/User'
import AuditLog      from '@/models/AuditLog'    // ← import AuditLog
import bcrypt        from 'bcryptjs'
import jwt           from 'jsonwebtoken'
import { serialize } from 'cookie'

// 1) CORS setup
const cors = Cors({
  origin: true,
  methods: ['POST','OPTIONS'],
  credentials: false,
})
function runMiddleware(req, res, fn) {
  return new Promise((resolve, reject) => {
    fn(req, res, err => (err ? reject(err) : resolve()))
  })
}

// 2) Rate limiting: max 5 login attempts per IP per 15 minutes
const limiter = rateLimit({
  interval:               15 * 60 * 1000,  // 15 minutes
  uniqueTokenPerInterval: 500,
})

// Ensure default body parser (needed by csurf)
export const config = { api: { bodyParser: true } }

export default async function handler(req, res) {
  // Debug
  console.log('🔥 LOGIN PAYLOAD ➞', req.method, req.body.email)

  // CORS & preflight
  await runMiddleware(req, res, cors)
  if (req.method === 'OPTIONS') {
    return res.status(200).end()
  }

  // CSRF check
  await csrf(req, res)

  // Rate limit
  try {
    const ip = req.headers['x-forwarded-for'] || req.socket.remoteAddress
    await limiter.check(res, 5, ip)
  } catch (err) {
    return res.status(err.status).json({ message: err.message })
  }

  // Only POST
  if (req.method !== 'POST') {
    res.setHeader('Allow', ['POST','OPTIONS'])
    return res.status(405).end(`Method ${req.method} Not Allowed`)
  }

  const { email, password } = req.body

  // Connect DB
  await dbConnect()

  // Admin login guard
  if (email === process.env.ADMIN_EMAIL && password === process.env.ADMIN_PASSWORD) {
    const adminUser = await User.findOne({ email })
    if (!adminUser) {
      return res.status(500).json({ message: 'Admin user not found.' })
    }

    // Log admin login
    await AuditLog.create({
      actor:      adminUser._id,
      action:     'USER_LOGIN',
      occurredAt: new Date(),
      details:    { email: adminUser.email, name: adminUser.fullName, role: 'admin' }
    })

    const adminToken = jwt.sign(
      { userId: adminUser._id.toString(), role: 'admin' },
      process.env.JWT_SECRET,
      { expiresIn: '1d' }
    )
    res.setHeader('Set-Cookie', serialize('token', adminToken, {
      httpOnly:  true,
      secure:    process.env.NODE_ENV === 'production',
      sameSite:  'lax',
      path:      '/',
      maxAge:    24 * 60 * 60,
    }))
    return res.status(200).json({ role: 'admin', token: adminToken })
  }

  // Normal user lookup
  const user = await User.findOne({ email })
  if (!user) {
    return res.status(401).json({ message: 'Invalid credentials' })
  }

  if (!user.emailVerified) {
    return res.status(403).json({ message: 'Please verify your email first.' })
  }

  const match = await bcrypt.compare(password, user.password)
  if (!match) {
    return res.status(401).json({ message: 'Invalid credentials' })
  }

  // Generate JWT
  const token = jwt.sign(
    { userId: user._id.toString(), role: user.role },
    process.env.JWT_SECRET,
    { expiresIn: '1d' }
  )

  // Set cookie
  res.setHeader('Set-Cookie', serialize('token', token, {
    httpOnly:  true,
    secure:    process.env.NODE_ENV === 'production',
    sameSite:  'lax',
    path:      '/',
    maxAge:    24 * 60 * 60,
  }))

  // Log user login
  await AuditLog.create({
    actor:      user._id,
    action:     'USER_LOGIN',
    occurredAt: new Date(),
    details:    { email: user.email, name: user.fullName, role: user.role }
  })

  // Return role & token
  return res.status(200).json({ role: user.role, token })
}
