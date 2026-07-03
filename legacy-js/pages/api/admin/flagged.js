// pages/api/admin/flagged.js

import dbConnect          from '@/lib/db'
import Report             from '@/models/Report'
import AuditLog           from '@/models/AuditLog'
import { getUserFromReq } from '@/lib/auth'

export default async function handler(req, res) {
  // 1) Only allow GET
  if (req.method !== 'GET') {
    res.setHeader('Allow', ['GET'])
    return res.status(405).json({ message: 'Method Not Allowed' })
  }

  // 2) Authenticate & authorize admin
  const me = await getUserFromReq(req, res)
  if (!me || me.role !== 'admin') {
    return res.status(403).json({ message: 'Forbidden: Admins only' })
  }

  try {
    // 3) Connect to the DB
    await dbConnect()

    // 4) Audit-log the action
    await AuditLog.create({
      actor:      me._id,
      action:     'FETCH_FLAGGED_LISTINGS',
      targetId:   null,
      occurredAt: new Date(),
      details:    {
        ip: req.headers['x-forwarded-for'] || req.socket.remoteAddress
      }
    })

    // 5) Fetch all reports (i.e. flagged listings)
    const reports = await Report.find({})
      .sort({ createdAt: -1 })
      .populate({ path: 'reportedBy', select: 'fullName email' })
      .populate({ path: 'listing',    select: 'title category' })
      .lean()

    // 6) Return exactly the same shape as /api/admin/reports
    return res.status(200).json({ reports })

  } catch (err) {
    console.error('Error fetching flagged listings:', err)
    return res.status(500).json({ message: 'Failed to load flagged listings' })
  }
}
