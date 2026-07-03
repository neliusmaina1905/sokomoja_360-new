// pages/api/admin/buyers.js

import dbConnect          from '@/lib/db'
import User               from '@/models/User'
import { getUserFromReq } from '@/lib/auth'
import AuditLog           from '@/models/AuditLog'

export default async function handler(req, res) {
  // 1) Only allow GET
  if (req.method !== 'GET') {
    res.setHeader('Allow', ['GET'])
    return res.status(405).json({ message: 'Method Not Allowed' })
  }

  // 2) Authenticate & authorize as admin
  const me = await getUserFromReq(req, res)
  if (!me || me.role !== 'admin') {
    return res.status(403).json({ message: 'Forbidden: Admins only' })
  }

  // 3) Connect to DB
  await dbConnect()

  // 4) Pull & default query params
  let { search = '', status = 'all', page = '1', limit = '10' } = req.query
  const pageNum = Math.max(1, parseInt(page, 10))
  const perPage = Math.max(1, parseInt(limit, 10))
  const skip    = (pageNum - 1) * perPage

  // 5) Build filter
  const filter = { role: 'buyer' }
  if (status === 'active')    filter.suspended = false
  if (status === 'suspended')  filter.suspended = true
  if (search) {
    const regex = { $regex: search, $options: 'i' }
    filter.$or = [
      { fullName: regex },
      { email:    regex },
      { phone:    regex }
    ]
  }

  try {
    // 6) Fetch total & page
    const [ totalCount, buyers ] = await Promise.all([
      User.countDocuments(filter),
      User.find(filter)
        .sort({ createdAt: -1 })
        .skip(skip)
        .limit(perPage)
        .lean()
    ])

    // 7) Audit-log the action
    await AuditLog.create({
      actor:      me._id,
      action:     'FETCH_BUYERS_LIST',
      targetId:   null,
      occurredAt: new Date(),
      details: {
        filter,
        page:       pageNum,
        perPage,
        ip: req.headers['x-forwarded-for'] || req.socket.remoteAddress
      }
    })

    // 8) Respond
    return res.status(200).json({
      buyers,
      pagination: {
        totalCount,
        page:       pageNum,
        perPage,
        totalPages: Math.ceil(totalCount / perPage)
      }
    })
  } catch (err) {
    console.error('Error fetching buyers:', err)
    return res.status(500).json({ message: 'Failed to load buyers' })
  }
}
