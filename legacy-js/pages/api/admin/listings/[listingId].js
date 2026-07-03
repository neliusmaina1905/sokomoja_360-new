// pages/api/admin/listings/[listingId].js

import dbConnect from '@/lib/db'
import Listing   from '@/models/Listing'
import AuditLog  from '@/models/AuditLog'
import { getUserFromReq } from '@/lib/auth'

export default async function handler(req, res) {
  // 1) Authenticate & authorize admin
  const admin = await getUserFromReq(req, res)
  if (!admin || admin.role !== 'admin') {
    return res.status(403).json({ message: 'Forbidden: Admins only' })
  }

  // 2) Connect to database
  await dbConnect()

  const { listingId } = req.query

  // ─── GET: fetch a single listing ───────────────────────────────
  if (req.method === 'GET') {
    const listing = await Listing.findById(listingId).lean()
    if (!listing) {
      return res.status(404).json({ message: 'Listing not found' })
    }

    // Audit‐log view action
    try {
      await AuditLog.create({
        actor:      admin._id,
        action:     'ADMIN_VIEW_LISTING',
        targetId:   listingId,
        occurredAt: new Date(),
        details:    { ip: req.headers['x-forwarded-for'] || req.socket.remoteAddress }
      })
    } catch (err) {
      console.error('AuditLog error:', err)
    }

    return res.status(200).json({ listing })
  }

  // ─── PUT: update listing fields ───────────────────────────────
  if (req.method === 'PUT') {
    const updates = req.body

    const listing = await Listing.findByIdAndUpdate(
      listingId,
      updates,
      { new: true, runValidators: true }
    ).lean()

    if (!listing) {
      return res.status(404).json({ message: 'Listing not found' })
    }

    // Audit‐log update action
    try {
      await AuditLog.create({
        actor:      admin._id,
        action:     'ADMIN_UPDATE_LISTING',
        targetId:   listingId,
        occurredAt: new Date(),
        details:    { updates, ip: req.headers['x-forwarded-for'] || req.socket.remoteAddress }
      })
    } catch (err) {
      console.error('AuditLog error:', err)
    }

    return res.status(200).json({ listing })
  }

  // 3) Method not allowed
  res.setHeader('Allow', ['GET', 'PUT'])
  return res.status(405).end(`Method ${req.method} Not Allowed`)
}
