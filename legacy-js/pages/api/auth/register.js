// pages/api/auth/register.js

import { csrf } from '@/lib/csrf'
import { rateLimit } from '@/lib/rateLimit'
import validator from 'validator'
import dbConnect from '@/lib/db'
import jwt from 'jsonwebtoken'
import bcrypt from 'bcryptjs'
import sendEmail from '@/lib/sendEmail'
import User from '@/models/User'
import AuditLog from '@/models/AuditLog'

// 1) Rate-limit: max 5 registrations per IP per 15 minutes
const limiter = rateLimit({
  interval:               15 * 60 * 1000,
  uniqueTokenPerInterval: 500,
})

// Ensure Next.js uses the default body parser (needed by csurf)
export const config = { api: { bodyParser: true } }

export default async function handler(req, res) {
  // 1) CSRF protection
  await csrf(req, res)

  // 2) Rate-limit by IP
  try {
    const ip = req.headers['x-forwarded-for'] || req.socket.remoteAddress
    await limiter.check(res, 5, ip)
  } catch (err) {
    return res.status(err.status).json({ message: err.message })
  }

  // 3) Only allow POST
  if (req.method !== 'POST') {
    res.setHeader('Allow', ['POST'])
    return res.status(405).json({ message: `Method ${req.method} Not Allowed` })
  }

  // 4) Destructure & normalize inputs (including social links)
  const {
    email,
    password,
    role,
    firstName    = '',
    lastName     = '',
    phone        = '',
    businessName = '',
    county       = '',
    constituency = '',
    ward         = '',
    nearbyTown   = '',
    facebook     = '',
    instagram    = '',
    twitter      = '',
    linkedin     = '',
    youtube      = '',
    tiktok       = '',
    website      = '',
  } = req.body

  const fullName  = `${firstName.trim()} ${lastName.trim()}`.trim()
  const phoneTrim = phone.trim()

  // 5) Validate email
  if (!validator.isEmail(email)) {
    return res.status(400).json({ message: 'Please provide a valid email address.' })
  }

  // 6) Password strength
  if (
    password.length < 8 ||
    !/[a-zA-Z]/.test(password) ||
    !/\d/.test(password)
  ) {
    return res.status(400).json({
      message:
        'Password must be at least 8 characters and include both letters and numbers.',
    })
  }

  // 7) Required fields
  if (!fullName || !role || !['buyer','seller'].includes(role)) {
    return res.status(400).json({ message: 'Missing or invalid role/fullName.' })
  }

  // 8) Enforce non-empty phone
  if (!phoneTrim) {
    return res.status(400).json({ message: 'Phone number is required.' })
  }

  // 9) Prevent duplicates & connect db
  await dbConnect()
  if (await User.findOne({ email })) {
    return res.status(409).json({ message: 'That email is already registered.' })
  }
  if (await User.findOne({ phone: phoneTrim })) {
    return res.status(409).json({ message: 'That phone number is already in use.' })
  }

  // 10) Hash password & insert user (with socialMedia)
  const passwordHash = await bcrypt.hash(password, 10)
  let newUser
  try {
    newUser = await User.create({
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
      socialMedia: {
        facebook,
        instagram,
        twitter,
        linkedin,
        youtube,
        tiktok,
        website,
      },
    })
  } catch (createErr) {
    console.error('USER_CREATE_ERROR:', createErr)
    return res
      .status(500)
      .json({ message: 'Failed to create user', error: createErr.message })
  }

  // 11) Log the signup event
  try {
    await AuditLog.create({
      actor:      newUser._id,
      action:     'USER_SIGNUP',
      occurredAt: new Date(),
      details: {
        email: newUser.email,
        name:  newUser.fullName,
        role:  newUser.role,
      },
    })
  } catch (logErr) {
    console.error('Failed to log signup:', logErr)
  }

  // 12) One-time JWT for email verification
  const token = jwt.sign(
    { id: newUser._id, email, fullName, role },
    process.env.JWT_SECRET,
    { expiresIn: '1d' }
  )

  // 13) Build verification URL
  const verifyUrl = `${process.env.NEXT_PUBLIC_BASE_URL}/api/auth/verify?token=${token}`

  // 14) Email content
  const html = `
    <div style="font-family:Arial,sans-serif;max-width:600px;margin:0 auto">
      <h1>SokoMoja360</h1>
      <p>Hello ${fullName},</p>
      <p>Click below to confirm your email:</p>
      <p><a href="${verifyUrl}">Confirm My Email</a></p>
    </div>
  `
  const text = `Hello ${fullName},\n\nConfirm: ${verifyUrl}`

  // 15) Send verification email
  try {
    const emailResult = await sendEmail({
      to:      email,
      subject: 'Please confirm your SokoMoja360 account',
      html,
      text,
    })
    return res.status(201).json({
      user:        { id: newUser._id, email, fullName, role },
      emailResult,
    })
  } catch (emailErr) {
    console.error('Registration error (email):', emailErr)
    const status  = emailErr.response?.status || 500
    const details = emailErr.details || emailErr.response?.data || emailErr.message
    return res.status(status).json({
      message: 'Could not send verification email',
      details,
    })
  }
}
