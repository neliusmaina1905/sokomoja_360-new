// pages/api/admin/buyers/[buyerId]/reviews.js

import dbConnect from '@/lib/db'
import Review from '@/models/Review'
import AuditLog from '@/models/AuditLog'
import { getUserFromReq } from '@/lib/auth'

export default async function handler(req, res) {
  // 1) Only GET allowed
  if (req.method !== 'GET') {
    res.setHeader('Allow', ['GET'])
    return res.status(405).json({ message: 'Method Not Allowed' })
  }

  // 2) Authenticate & authorize admin
  const admin = await getUserFromReq(req, res)
  if (!admin || admin.role !== 'admin') {
    return res.status(403).json({ message: 'Forbidden: Admins only' })
  }

  const { buyerId } = req.query
  if (!buyerId) {
    return res.status(400).json({ message: 'buyerId is required' })
  }

  // 3) Fetch reviews
  await dbConnect()
  const reviews = await Review.find({ buyer: buyerId })
    .sort({ createdAt: -1 })
    .lean()

  // 4) Audit-log the action
  try {
    await AuditLog.create({
      actor:      admin._id,
      action:     'FETCH_BUYER_REVIEWS',
      targetId:   buyerId,
      occurredAt: new Date(),
      details:    { ip: req.headers['x-forwarded-for'] || req.socket.remoteAddress }
    })
  } catch (err) {
    console.error('AuditLog error:', err)
  }

  // 5) Return
  return res.status(200).json({ reviews })
}
