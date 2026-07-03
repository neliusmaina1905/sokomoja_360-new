// pages/api/auth/forgot-password.js

import { csrf }       from '@/lib/csrf'
import { rateLimit }  from '@/lib/rateLimit'
import dbConnect      from '@/lib/db'
import User           from '@/models/User'
import crypto         from 'crypto'
import sendEmail      from '@/lib/sendEmail'

export const config = { api: { bodyParser: true } }

// 1) Set up rate-limiting: max 3 requests per IP per 15 minutes
const limiter = rateLimit({
  interval:               15 * 60 * 1000, // 15 minutes
  uniqueTokenPerInterval: 500,
})

export default async function handler(req, res) {
  // 2) CSRF protection
  await csrf(req, res)

  // 3) Throttle by IP
  try {
    const ip = req.headers['x-forwarded-for'] || req.socket.remoteAddress
    await limiter.check(res, 3, ip)
  } catch (err) {
    return res.status(err.status).json({ message: err.message })
  }

  // 4) Only POST allowed
  if (req.method !== 'POST') {
    res.setHeader('Allow', ['POST'])
    return res.status(405).json({ message: 'Method not allowed' })
  }

  // 5) Validate input
  const { email } = req.body
  if (!email) {
    return res.status(400).json({ message: 'Email is required' })
  }

  // 6) Connect & lookup
  await dbConnect()
  const user = await User.findOne({ email })
  // Always respond 200 to avoid account enumeration
  if (!user) {
    return res
      .status(200)
      .json({ message: 'If that email exists, a reset link has been sent.' })
  }

  // 7) Generate & store token
  const token = crypto.randomBytes(32).toString('hex')
  user.resetToken       = token
  user.resetTokenExpiry = Date.now() + 30 * 60 * 1000 // 30 minutes
  await user.save()

  const resetLink = `${process.env.NEXT_PUBLIC_BASE_URL}/reset-password?token=${token}`

  // 8) Build email
  const html = `
    <p>Hi ${user.fullName || email.split('@')[0]},</p>
    <p>You requested a password reset on <strong>SokoMoja360</strong>. Click below to choose a new one:</p>
    <p style="text-align:center;">
      <a href="${resetLink}" style="
        display:inline-block;
        background-color:#ffc107;
        color:#001f3f;
        text-decoration:none;
        padding:0.6rem 1.2rem;
        border-radius:4px;
        font-weight:bold;
      ">
        Reset My Password
      </a>
    </p>
    <p>If that button doesn’t work, copy &amp; paste this link:</p>
    <p><a href="${resetLink}">${resetLink}</a></p>
    <hr/>
    <p style="font-size:0.75rem;color:#777;">
      If you didn’t request this, ignore this email or <a href="mailto:support@sokomoja360.co.ke">contact support</a>.
    </p>
    <p style="font-size:0.75rem;color:#777;">
      Check your spam/junk folder if you don’t see this in your inbox.
    </p>
  `
  const text = `You requested a password reset on SokoMoja360: ${resetLink}`

  // 9) Send email (errors are logged but do not block response)
  try {
    await sendEmail({
      to:      user.email,
      subject: '🔑 Reset your SokoMoja360 password',
      html,
      text,
    })
  } catch (err) {
    console.error('⚠️ Forgot-password email error (ignored):', err)
  }

  // 10) Final response
  return res
    .status(200)
    .json({ message: 'If that email exists, a reset link has been sent.' })
}
