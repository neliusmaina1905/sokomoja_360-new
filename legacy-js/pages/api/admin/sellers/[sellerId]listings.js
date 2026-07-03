// pages/api/admin/sellers/[sellerId]/listings.js

import dbConnect          from '@/lib/db'
import Listing            from '@/models/Listing'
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

  // 4) Fetch listings for the given seller
  const { sellerId } = req.query
  const listings = await Listing.find({ seller: sellerId })
    .sort({ createdAt: -1 })
    .lean()

  // 5) Audit-log this action
  try {
    await AuditLog.create({
      actor:      admin._id,
      action:     'ADMIN_FETCH_SELLER_LISTINGS',
      targetId:   sellerId,
      occurredAt: new Date(),
      details:    { count: listings.length, ip: req.headers['x-forwarded-for'] || req.socket.remoteAddress }
    })
  } catch (err) {
    console.error('AuditLog error:', err)
  }

  // 6) Return the listings
  return res.status(200).json({ listings })
}
