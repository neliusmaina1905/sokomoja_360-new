// pages/api/admin/reports/[reportId].js

import { getUserFromReq } from '@/lib/auth'
import dbConnect          from '@/lib/db'
import Listing            from '@/models/Listing'
import AuditLog           from '@/models/AuditLog'

export default async function handler(req, res) {
  const { reportId } = req.query

  // 1) Only DELETE allowed
  if (req.method !== 'DELETE') {
    res.setHeader('Allow', ['DELETE'])
    return res.status(405).json({ message: 'Method Not Allowed' })
  }

  // 2) Authenticate & authorize admin
  const admin = await getUserFromReq(req, res)
  if (!admin || admin.role !== 'admin') {
    return res.status(403).json({ message: 'Forbidden: Admins only' })
  }

  // 3) Connect to DB
  await dbConnect()

  // 4) Parse composite reportId: "<listingId>_<timestamp>"
  const [listingId, ts] = reportId.split('_')
  if (!listingId || !ts) {
    return res.status(400).json({ message: 'Invalid report ID' })
  }

  // 5) Load listing
  const listing = await Listing.findById(listingId)
  if (!listing) {
    return res.status(404).json({ message: 'Listing not found' })
  }

  // 6) Remove the matching report
  const before = listing.reports.length
  listing.reports = listing.reports.filter(
    r => r.createdAt.getTime().toString() !== ts
  )

  if (listing.reports.length === before) {
    return res.status(404).json({ message: 'Report not found' })
  }

  await listing.save()

  // 7) Audit‐log the dismissal
  try {
    await AuditLog.create({
      actor:      admin._id,
      action:     'ADMIN_DISMISS_REPORT',
      targetId:   listingId,
      occurredAt: new Date(),
      details:    { dismissedReportTs: ts, ip: req.headers['x-forwarded-for'] || req.socket.remoteAddress }
    })
  } catch (err) {
    console.error('AuditLog error:', err)
  }

  // 8) Respond
  return res.status(200).json({ message: 'Report dismissed' })
}
