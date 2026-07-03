// pages/api/auth/verify-email.js

import jwt from 'jsonwebtoken'
import dbConnect from '@/lib/db'
import User from '@/models/User'
import AuditLog from '@/models/AuditLog'   // ← import AuditLog

export default async function handler(req, res) {
  const { token } = req.query
  if (!token) {
    return res.redirect(`/login?error=Invalid%20or%20expired%20token`)
  }

  try {
    // 1) verify the token
    const { userId } = jwt.verify(token, process.env.JWT_SECRET)
    await dbConnect()

    // 2) find & update user
    const user = await User.findById(userId)
    if (!user) throw new Error('User not found')
    user.emailVerified = true
    await user.save()

    // 3) Log the email verification
    try {
      await AuditLog.create({
        actor:      user._id,
        action:     'USER_EMAIL_VERIFIED',
        occurredAt: new Date(),
        details:    {
          email: user.email,
          name:  user.fullName,
          role:  user.role
        }
      })
    } catch (logErr) {
      console.error('Failed to log email verification:', logErr)
    }

    // 4) issue a new auth cookie so they’re “logged in”
    const authToken = jwt.sign(
      { userId: user._id, role: user.role },
      process.env.JWT_SECRET,
      { expiresIn: '7d' }
    )
    res.setHeader(
      'Set-Cookie',
      `token=${authToken}; Path=/; HttpOnly; Max-Age=${7*24*60*60}`
    )

    // 5) redirect into the “verify your documents” prompt
    return res.redirect('/verify-prompt')
  } catch (err) {
    console.error('Verify-email error:', err)
    return res.redirect(`/login?error=Invalid%20or%20expired%20token`)
  }
}
