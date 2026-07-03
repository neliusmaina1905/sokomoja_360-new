// pages/api/admin/analytics-advanced.js

import dbConnect          from '@/lib/db'
import { getUserFromReq } from '@/lib/auth'
import AuditLog           from '@/models/AuditLog'
import User               from '@/models/User'
import Listing            from '@/models/Listing'
import Inquiry            from '@/models/Inquiry'

export default async function handler(req, res) {
  if (req.method !== 'GET') {
    res.setHeader('Allow', ['GET'])
    return res.status(405).json({ message: `Method ${req.method} Not Allowed` })
  }

  // 1) Authenticate & authorize admin
  const me = await getUserFromReq(req, res)
  if (!me || me.role !== 'admin') {
    return res.status(403).json({ message: 'Forbidden: Admins only' })
  }

  await dbConnect()

  // 2) Audit-log the access
  await AuditLog.create({
    actor:      me._id,
    action:     'VIEW_ADVANCED_ANALYTICS',
    targetId:   null,
    occurredAt: new Date(),
    details:    { ip: req.headers['x-forwarded-for'] || req.socket.remoteAddress }
  })

  try {
    // 3) Acquisition funnel metrics
    const signups       = await User.countDocuments()
    const verified      = await User.countDocuments({ role: 'seller', emailVerified: true })
    const listingsCount = await Listing.countDocuments()

    // 4) Engagement metrics
    const totalSellers           = await User.countDocuments({ role: 'seller' })
    const totalInquiries         = await Inquiry.countDocuments()
    const avgListingsPerSeller   = totalSellers ? listingsCount / totalSellers : 0
    const avgInquiriesPerListing = listingsCount ? totalInquiries / listingsCount   : 0
    const avgInquiriesPerSeller  = totalSellers ? totalInquiries / totalSellers     : 0

    // 5) Return combined payload
    return res.status(200).json({
      funnel: {
        signups,
        verified,
        listings: listingsCount,
      },
      engagement: {
        avgListingsPerSeller,
        avgInquiriesPerListing,
        avgInquiriesPerSeller,
      },
    })
  } catch (err) {
    console.error('Advanced analytics error:', err)
    return res
      .status(500)
      .json({ message: 'Failed to compute advanced analytics' })
  }
}
