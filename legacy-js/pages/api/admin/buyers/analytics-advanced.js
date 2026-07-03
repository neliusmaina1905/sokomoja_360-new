// pages/api/admin/analytics-advanced.js

import dbConnect from '@/lib/db'
import User from '@/models/User'
import Listing from '@/models/Listing'
import Inquiry from '@/models/Inquiry'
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

  // 3) Connect to database
  await dbConnect()

  // 4) Core counts
  const totalSignups   = await User.countDocuments()
  const totalVerified  = await User.countDocuments({ verified: true })
  const totalSellers   = await User.countDocuments({ role: 'seller' })
  const totalBuyers    = await User.countDocuments({ role: 'buyer' })
  const totalListings  = await Listing.countDocuments()
  const totalInquiries = await Inquiry.countDocuments()

  // 5) Build funnel & engagement metrics
  const funnel = {
    signups:  totalSignups,
    verified: totalVerified,
    listings: totalListings,
  }

  const engagement = {
    avgListingsPerSeller:   totalSellers   ? totalListings  / totalSellers   : 0,
    avgInquiriesPerListing: totalListings  ? totalInquiries / totalListings   : 0,
    avgInquiriesPerSeller:  totalSellers   ? totalInquiries / totalSellers    : 0,
  }

  // 6) Audit-log the action
  try {
    await AuditLog.create({
      actor:      admin._id,
      action:     'FETCH_ADVANCED_ANALYTICS',
      targetId:   null,
      occurredAt: new Date(),
      details:    { ip: req.headers['x-forwarded-for'] || req.socket.remoteAddress }
    })
  } catch (err) {
    console.error('AuditLog error:', err)
  }

  // 7) Return the response
  return res.status(200).json({ funnel, engagement })
}
