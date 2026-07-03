// pages/api/auth/refresh.js

import { verify, sign } from 'jsonwebtoken'
import { serialize, parse } from 'cookie'
import dbConnect from '@/lib/db'
import User from '@/models/User'

export default async function handler(req, res) {
  if (req.method !== 'POST') {
    res.setHeader('Allow', ['POST'])
    return res.status(405).json({ message: 'Method not allowed' })
  }

  // 1) Parse cookies to get refresh token
  const cookies = parse(req.headers.cookie || '')
  const refreshToken = cookies.refresh_token
  if (!refreshToken) {
    return res.status(401).json({ message: 'Missing refresh token' })
  }

  let payload
  try {
    // 2) Verify the refresh token
    payload = verify(refreshToken, process.env.JWT_REFRESH_SECRET)
  } catch (err) {
    console.error('Refresh error:', err)
    return res.status(401).json({ message: 'Invalid or expired refresh token' })
  }

  // 3) Optionally check DB for session validity
  await dbConnect()
  const user = await User.findById(payload.userId)
  if (!user) {
    return res.status(401).json({ message: 'User not found' })
  }

  // 4) Issue new access token (15m)
  const newAccessToken = sign(
    { userId: user._id, role: user.role },
    process.env.JWT_SECRET,
    { expiresIn: '15m' }
  )

  // 5) Rotate refresh token (7d)
  const newRefreshToken = sign(
    { userId: user._id, role: user.role },
    process.env.JWT_REFRESH_SECRET,
    { expiresIn: '7d' }
  )

  // 6) Set both cookies
  res.setHeader('Set-Cookie', [
    serialize('access_token', newAccessToken, {
      httpOnly: true,
      secure:   process.env.NODE_ENV === 'production',
      sameSite: 'lax',
      path:     '/',
      maxAge:   15 * 60, // 15 minutes
    }),
    serialize('refresh_token', newRefreshToken, {
      httpOnly: true,
      secure:   process.env.NODE_ENV === 'production',
      sameSite: 'lax',
      path:     '/api/auth/refresh',
      maxAge:   7 * 24 * 60 * 60, // 7 days
    }),
  ])

  return res.status(200).json({ message: 'Tokens refreshed' })
}
