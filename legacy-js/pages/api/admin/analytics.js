// pages/api/admin/analytics.js

import dbConnect          from '@/lib/db'
import { getUserFromReq } from '@/lib/auth'
import AuditLog           from '@/models/AuditLog'
import User               from '@/models/User'
import Listing            from '@/models/Listing'
import Report             from '@/models/Report'

export default async function handler(req, res) {
  if (req.method !== 'GET') {
    res.setHeader('Allow', ['GET'])
    return res.status(405).json({ message: 'Method Not Allowed' })
  }

  try {
    // ── Authenticate & authorize admin ───────────────────────────────
    const me = await getUserFromReq(req, res)
    if (!me || me.role !== 'admin') {
      return res.status(401).json({ message: 'Admins only' })
    }

    await dbConnect()

    // ── Audit-log the action ────────────────────────────────────────
    await AuditLog.create({
      actor:      me._id,
      action:     'VIEW_ANALYTICS',
      targetId:   null,
      occurredAt: new Date(),
      details:    { ip: req.headers['x-forwarded-for'] || req.socket.remoteAddress }
    })

    // ── Date range ──────────────────────────────────────────────────
    const now        = new Date()
    const oneWeekAgo = new Date(now)
    oneWeekAgo.setDate(now.getDate() - 7) // full 7 days back

    // ── Parallel queries & aggregations ─────────────────────────────
    const [
      newUsers,
      newListings,
      rawDaily,
      rawStatus,
      rawCategory,
      rawGeo,
      rawAvgPrice,
      rawTop,
      topViewedDocs,
      rawFlags
    ] = await Promise.all([
      User.countDocuments({ createdAt: { $gte: oneWeekAgo } }),
      Listing.countDocuments({ createdAt: { $gte: oneWeekAgo } }),
      Listing.aggregate([
        { $match: { createdAt: { $gte: oneWeekAgo } } },
        { $project: { day: { $dateToString: { format: '%Y-%m-%d', date: '$createdAt' } } } },
        { $group:   { _id: '$day', count: { $sum: 1 } } },
        { $sort:    { _id: 1 } }
      ]),
      Listing.aggregate([
        { $group: { _id: '$status', count: { $sum: 1 } } }
      ]),
      Listing.aggregate([
        { $group: { _id: '$category', count: { $sum: 1 } } }
      ]),
      Listing.aggregate([
        { $group: { _id: '$location.county', count: { $sum: 1 } } }
      ]),
      Listing.aggregate([
        { $group: { _id: '$category', avgPrice: { $avg: '$price' } } }
      ]),
      Listing.aggregate([
        { $match: { createdAt: { $gte: oneWeekAgo } } },
        { $group: { _id: '$seller', volume: { $sum: 1 } } },
        { $sort:  { volume: -1 } },
        { $limit: 5 },
        {
          $lookup: {
            from:         'users',
            localField:   '_id',
            foreignField: '_id',
            as:           'user'
          }
        },
        { $unwind: '$user' }
      ]),
      Listing.find()
        .sort({ views: -1 })
        .limit(5)
        .select('title views')
        .lean(),
      Report.aggregate([
        { $match: { status: 'pending' } },
        { $group: { _id: '$listing' } },
        { $count: 'count' }
      ])
    ])

    // ── Post-process & normalize ────────────────────────────────────
    // 1) build full 7-day trends array
    const dailyMap = rawDaily.reduce((m, d) => {
      m[d._id] = d.count
      return m
    }, {})
    const dailyTrends = []
    for (let d = new Date(oneWeekAgo); d <= now; d.setDate(d.getDate() + 1)) {
      const day = d.toISOString().split('T')[0]
      dailyTrends.push({ date: day, count: dailyMap[day] || 0 })
    }

    // 2) simple mappings
    const statusBreakdown = (rawStatus || []).map(s => ({
      status: s._id,
      count:  s.count
    }))
    const categoryBreakdown = (rawCategory || []).map(c => ({
      category: c._id,
      count:    c.count
    }))
    const geoBreakdown = (rawGeo || []).map(g => ({
      county: g._id || 'Unknown',
      count:  g.count
    }))
    const avgPricePerCategory = (rawAvgPrice || []).map(a => ({
      category: a._id,
      avgPrice: Math.round(a.avgPrice * 100) / 100
    }))
    const topSellers = (rawTop || []).map(s => ({
      id:     s._id.toString(),
      name:   s.user.fullName,
      volume: s.volume
    }))
    const topViewed = (topViewedDocs || []).map(l => ({
      id:    l._id.toString(),
      title: l.title,
      views: l.views || 0
    }))
    const flaggedListings = rawFlags.length ? rawFlags[0].count : 0

    // ── Return all analytics ────────────────────────────────────────
    return res.status(200).json({
      lastUpdated:         now.toISOString(),
      newUsers,
      newListings,
      dailyTrends,
      statusBreakdown,
      categoryBreakdown,
      geoBreakdown,
      avgPricePerCategory,
      topSellers,
      topViewed,
      flaggedListings
    })

  } catch (err) {
    console.error('Analytics error:', err)
    return res.status(500).json({ message: 'Internal server error' })
  }
}
