// pages/api/admin/buyers/[buyerId].js

import dbConnect from '@/lib/db'
import User from '@/models/User'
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

  // 3) Connect and fetch buyer
  await dbConnect()
  const buyer = await User.findById(buyerId)
    .select('-password')
    .lean()
  if (!buyer) {
    return res.status(404).json({ message: 'Buyer not found' })
  }

  // 4) Audit‐log the action
  try {
    await AuditLog.create({
      actor:      admin._id,
      action:     'FETCH_BUYER',
      targetId:   buyerId,
      occurredAt: new Date(),
      details:    { ip: req.headers['x-forwarded-for'] || req.socket.remoteAddress }
    })
  } catch (err) {
    console.error('AuditLog error:', err)
  }

  // 5) Return the buyer record
  return res.status(200).json({ buyer })
}
