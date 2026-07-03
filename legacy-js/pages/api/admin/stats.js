// pages/api/admin/stats.js

import dbConnect          from '@/lib/db'
import User               from '@/models/User'
import Listing            from '@/models/Listing'
import AuditLog           from '@/models/AuditLog'
import { getUserFromReq } from '@/lib/auth'

export default async function handler(req, res) {
  // Only GET allowed
  if (req.method !== 'GET') {
    res.setHeader('Allow', ['GET'])
    return res.status(405).json({ message: 'Method not allowed' })
  }

  // 1) Authenticate & authorize admin
  const me = await getUserFromReq(req, res)
  if (!me || me.role !== 'admin') {
    return res.status(403).json({ message: 'Forbidden: Admins only' })
  }

  await dbConnect()

  // 2) Audit-log the stats fetch
  try {
    await AuditLog.create({
      actor:      me._id,
      action:     'FETCH_ADMIN_STATS',
      targetId:   null,
      occurredAt: new Date(),
      details:    { ip: req.headers['x-forwarded-for'] || req.socket.remoteAddress }
    })
  } catch (err) {
    console.error('AuditLog error:', err)
  }

  // 3) Compute core counts
  const [ totalSellers, totalBuyers, totalListings ] = await Promise.all([
    User.countDocuments({ role: 'seller' }),
    User.countDocuments({ role: 'buyer' }),
    Listing.countDocuments({}),
  ])

  // 4) Total reports across all listings
  const reportsAgg = await Listing.aggregate([
    { $project: { reportCount: { $size: { $ifNull: ['$reports', []] } } } },
    { $group:   { _id: null, total: { $sum: '$reportCount' } } }
  ])
  const totalReports = reportsAgg[0]?.total || 0

  // 5) Fetch 5 most recent listings
  const recentDocs = await Listing.find({})
    .sort({ createdAt: -1 })
    .limit(5)
    .select('title category createdAt status seller')
    .populate('seller', 'fullName')
    .lean()

  const recentListings = recentDocs.map(doc => ({
    id:         doc._id.toString(),
    title:      doc.title,
    sellerName: doc.seller.fullName,
    category:   doc.category,
    date:       doc.createdAt.toISOString().split('T')[0],
    status:     doc.status.toLowerCase(),
  }))

  // 6) Return payload exactly as dashboard expects
  return res.status(200).json({
    sellers:        totalSellers,
    buyers:         totalBuyers,
    listings:       totalListings,
    reports:        totalReports,
    recentListings,
  })
}
