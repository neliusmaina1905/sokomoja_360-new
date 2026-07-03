// pages/api/auth/verify.js

import { csrf }       from '@/lib/csrf'
import { rateLimit }  from '@/lib/rateLimit'
import jwt            from 'jsonwebtoken'
import dbConnect      from '@/lib/db'
import User           from '@/models/User'
import AuditLog       from '@/models/AuditLog'    // ← import AuditLog
import cookie         from 'cookie'

export const config = { api: { bodyParser: true } }

// Rate‐limit: max 10 verify attempts per IP per 15 minutes
const limiter = rateLimit({
  interval:               15 * 60 * 1000, // 15 minutes
  uniqueTokenPerInterval: 500,
})

export default async function handler(req, res) {
  // 1) CSRF check (throws if invalid/missing)
  await csrf(req, res)

  // 2) Throttle by IP
  try {
    const ip = req.headers['x-forwarded-for'] || req.socket.remoteAddress
    await limiter.check(res, 10, ip)
  } catch (err) {
    return res.status(err.status).json({ message: err.message })
  }

  // 3) Only allow GET for email verification
  if (req.method !== 'GET') {
    res.setHeader('Allow', ['GET'])
    return res.status(405).end(`Method ${req.method} Not Allowed`)
  }

  // 4) Verify token
  const { token } = req.query
  if (!token) {
    return res.status(400).send('Missing token')
  }
  let payload
  try {
    payload = jwt.verify(token, process.env.JWT_SECRET)
  } catch (err) {
    console.error('Invalid or expired verification token:', err)
    return res.status(400).send('Invalid or expired token')
  }

  // 5) Pull out registration fields from the JWT
  const {
    email,
    passwordHash,
    fullName,
    role,
    phone        = '',
    businessName = '',
    county       = '',
    constituency = '',
    ward         = '',
    nearbyTown   = '',
  } = payload

  const phoneTrim = phone.trim()

  // 6) Connect to the DB
  await dbConnect()

  // 7) Find or create the user
  let user = await User.findOne({ email })

  if (!user) {
    // **NEW USER**: now we *do* require a phone in the token
    if (!phoneTrim) {
      return res.status(400).send('Cannot verify account without phone number.')
    }
    user = await User.create({
      email,
      password:      passwordHash,
      fullName,
      role,
      phone:         phoneTrim,
      businessName,
      county,
      constituency,
      ward,
      nearbyTown,
      emailVerified: true,
      verification:  { status: 'unsubmitted' },
    })

    // Log signup & verification
    try {
      await AuditLog.create({
        actor:      user._id,
        action:     'USER_SIGNUP',
        occurredAt: new Date(),
        details:    { email, name: fullName, role }
      })
      await AuditLog.create({
        actor:      user._id,
        action:     'USER_EMAIL_VERIFIED',
        occurredAt: new Date(),
        details:    { email, name: fullName, role }
      })
    } catch (logErr) {
      console.error('Failed to log signup/verify:', logErr)
    }

  } else if (!user.emailVerified) {
    // **EXISTING but unverified**: update fields then verify
    if (phoneTrim)        user.phone         = phoneTrim
    if (businessName)     user.businessName  = businessName
    if (county)           user.county        = county
    if (constituency)     user.constituency  = constituency
    if (ward)             user.ward          = ward
    if (nearbyTown)       user.nearbyTown    = nearbyTown

    user.emailVerified = true
    await user.save()

    // Log email verification
    try {
      await AuditLog.create({
        actor:      user._id,
        action:     'USER_EMAIL_VERIFIED',
        occurredAt: new Date(),
        details:    { email, name: user.fullName, role: user.role }
      })
    } catch (logErr) {
      console.error('Failed to log email verification:', logErr)
    }
  }
  // else: already verified—no DB changes needed

  // 8) Issue auth cookie and redirect
  const authToken = jwt.sign(
    { userId: user._id, role: user.role },
    process.env.JWT_SECRET,
    { expiresIn: '1d' }
  )
  res.setHeader(
    'Set-Cookie',
    cookie.serialize('token', authToken, {
      httpOnly: true,
      secure:   process.env.NODE_ENV === 'production',
      sameSite: 'lax',
      path:     '/',
      maxAge:   24 * 60 * 60, // 1 day
    })
  )

  // 9) Redirect to the appropriate UI
  if (role === 'seller') {
    return res.writeHead(302, { Location: '/verify-now' }).end()
  } else {
    return res.writeHead(302, { Location: '/dashboard/buyer' }).end()
  }
}
