// pages/api/admin/sellers/[sellerId].js

import dbConnect          from '@/lib/db'
import User               from '@/models/User'
import AuditLog           from '@/models/AuditLog'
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

  // 3) Connect to the database
  await dbConnect()

  // 4) Fetch the seller by ID
  const { sellerId } = req.query
  const seller = await User.findById(sellerId)
    .select('-password')
    .lean()
  if (!seller) {
    return res.status(404).json({ message: 'Seller not found' })
  }

  // 5) Audit-log this view action
  try {
    await AuditLog.create({
      actor:      admin._id,
      action:     'ADMIN_VIEW_SELLER',
      targetId:   sellerId,
      occurredAt: new Date(),
      details:    { ip: req.headers['x-forwarded-for'] || req.socket.remoteAddress }
    })
  } catch (err) {
    console.error('AuditLog error:', err)
  }

  // 6) Return the seller and any uploaded documents
  return res.status(200).json({
    seller,
    documents: seller.documents || []
  })
}
