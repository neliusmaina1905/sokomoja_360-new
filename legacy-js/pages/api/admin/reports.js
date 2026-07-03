// pages/api/admin/reports.js

import { parse }       from 'cookie'
import jwt             from 'jsonwebtoken'
import dbConnect       from '@/lib/db'
import User            from '@/models/User'
import Listing         from '@/models/Listing'
import AuditLog        from '@/models/AuditLog'

export default async function handler(req, res) {
  if (req.method !== 'GET') {
    res.setHeader('Allow', ['GET'])
    return res.status(405).json({ message: 'Method Not Allowed' })
  }

  // ── 1) Authenticate & authorize admin ──────────────────────────────
  const { token } = parse(req.headers.cookie || '')
  if (!token) {
    return res.status(401).json({ message: 'Not authenticated' })
  }

  let payload
  try {
    payload = jwt.verify(token, process.env.JWT_SECRET)
  } catch {
    return res.status(401).json({ message: 'Invalid or expired token' })
  }

  await dbConnect()
  const admin = await User.findById(payload.id || payload.userId).lean()
  if (!admin || admin.role !== 'admin') {
    return res.status(403).json({ message: 'Forbidden: Admins only' })
  }
  // ────────────────────────────────────────────────────────────────────

  // ── 2) Audit‐log the action ─────────────────────────────────────────
  try {
    await AuditLog.create({
      actor:      admin._id,
      action:     'FETCH_REPORTS',
      targetId:   null,
      occurredAt: new Date(),
      details:    { ip: req.headers['x-forwarded-for'] || req.socket.remoteAddress }
    })
  } catch (err) {
    console.error('AuditLog error:', err)
    // proceed even if logging fails
  }
  // ────────────────────────────────────────────────────────────────────

  // ── 3) Load listings with reports ──────────────────────────────────
  const listings = await Listing.find({ 'reports.0': { $exists: true } })
    .select('title categoryGroup category reports')
    .populate({ path: 'reports.user', select: 'fullName email' })
    .lean()

  // ── 4) Flatten and sort reports ────────────────────────────────────
  const reports = []
  listings.forEach(listing => {
    listing.reports.forEach(r => {
      reports.push({
        _id: `${listing._id}_${r.createdAt.getTime()}`,
        listing: {
          _id:           listing._id.toString(),
          title:         listing.title,
          categoryGroup: listing.categoryGroup,
          category:      listing.category,
        },
        reportedBy: {
          fullName: r.user?.fullName || '—',
          email:    r.user?.email    || '—',
        },
        reason:    r.reason,
        createdAt: r.createdAt.toISOString(),
        status:    'pending',
      })
    })
  })
  reports.sort((a, b) => new Date(b.createdAt) - new Date(a.createdAt))
  // ────────────────────────────────────────────────────────────────────

  return res.status(200).json({ reports })
}
