// pages/api/admin/listings.js

import dbConnect          from '@/lib/db'
import Listing            from '@/models/Listing'
import AuditLog           from '@/models/AuditLog'
import { getUserFromReq } from '@/lib/auth'

export default async function handler(req, res) {
  // 1) Only allow GET and PUT
  if (!['GET', 'PUT'].includes(req.method)) {
    res.setHeader('Allow', ['GET', 'PUT'])
    return res.status(405).json({ message: 'Method not allowed' })
  }

  // 2) Admin authentication
  const me = await getUserFromReq(req, res)
  if (!me || me.role !== 'admin') {
    return res.status(403).json({ message: 'Forbidden: Admins only' })
  }

  await dbConnect()

  if (req.method === 'GET') {
    // 3) Audit‐log the fetch
    await AuditLog.create({
      actor:      me._id,
      action:     'FETCH_ADMIN_LISTINGS',
      targetId:   null,
      occurredAt: new Date(),
      details:    { ip: req.headers['x-forwarded-for'] || req.socket.remoteAddress }
    })

    // 4) Filtering & pagination
    const {
      search   = '',
      status   = 'all',
      category = 'all',
      page     = '1',
      limit    = '10',
    } = req.query

    const filter = {}
    if (status   !== 'all') filter.status   = status
    if (category !== 'all') filter.category = category
    if (search) {
      const regex = { $regex: search, $options: 'i' }
      filter.$or = [
        { title:       regex },
        { description: regex }
      ]
    }

    const pageNum = Math.max(1, parseInt(page, 10))
    const perPage = Math.max(1, parseInt(limit, 10))
    const skip    = (pageNum - 1) * perPage

    const [ totalCount, listings ] = await Promise.all([
      Listing.countDocuments(filter),
      Listing.find(filter)
        .sort({ createdAt: -1 })
        .skip(skip)
        .limit(perPage)
        .populate('seller', 'fullName email')
        .lean()
    ])

    return res.status(200).json({
      listings,
      pagination: {
        totalCount,
        page:       pageNum,
        perPage,
        totalPages: Math.ceil(totalCount / perPage),
      }
    })
  }

  // ─── PUT: update listing status ────────────────────────────────
  const { listingId, status: newStatus } = req.body
  if (!listingId || !newStatus) {
    return res.status(400).json({ message: 'Missing listingId or status' })
  }

  // 5) Audit‐log the status change
  await AuditLog.create({
    actor:      me._id,
    action:     'UPDATE_LISTING_STATUS',
    targetId:   listingId,
    occurredAt: new Date(),
    details:    { newStatus, ip: req.headers['x-forwarded-for'] || req.socket.remoteAddress }
  })

  // 6) Perform the update
  const updated = await Listing.findByIdAndUpdate(
    listingId,
    { status: newStatus },
    { new: true }
  ).lean()

  if (!updated) {
    return res.status(404).json({ message: 'Listing not found' })
  }

  return res.status(200).json({ listing: updated })
}
