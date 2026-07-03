// pages/api/auth/me.js

import { parse } from 'cookie'
import jwt from 'jsonwebtoken'
import dbConnect from '@/lib/db'
import User from '@/models/User'

export default async function handler(req, res) {
  if (req.method !== 'GET') {
    return res.status(405).end()
  }

  // 1) Extract JWT from cookies
  const { token } = parse(req.headers.cookie || '')
  if (!token) {
    return res.status(401).json({ message: 'Not authenticated' })
  }

  // 2) Verify token
  let decoded
  try {
    decoded = jwt.verify(token, process.env.JWT_SECRET)
  } catch {
    return res.status(401).json({ message: 'Invalid or expired token' })
  }

  // 3) Fetch user from database (excluding password & __v)
  await dbConnect()
  const user = await User.findById(decoded.userId)
    .select('-password -__v')
    .lean()

  if (!user) {
    return res.status(404).json({ message: 'User not found' })
  }

  // 4) Destructure fields directly off user
  const {
    _id,
    role,
    email,
    fullName,
    emailVerified,
    phone = '',
    businessName = '',
    county = '',
    constituency = '',
    ward = '',
    nearbyTown = '',
    facebook = '',
    instagram = '',
    twitter = '',
    linkedin = '',
    youtube = '',
    tiktok = '',
    website = '',
    verification = {},
  } = user

  // 5) Return consolidated user payload
  res.status(200).json({
    userId:       _id.toString(),
    role,
    email,
    fullName,
    emailVerified,
    phone,
    businessName,
    county,
    constituency,
    ward,
    nearbyTown,
    facebook,
    instagram,
    twitter,
    linkedin,
    youtube,
    tiktok,
    website,
    verification,
  })
}
