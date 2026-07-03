// pages/api/admin/approve-listing.js

import dbConnect          from '@/lib/db'
import { getUserFromReq } from '@/lib/auth'
import Listing            from '@/models/Listing'
import AuditLog           from '@/models/AuditLog'

export default async function handler(req, res) {
  if (req.method !== 'POST') {
    res.setHeader('Allow', ['POST'])
    return res.status(405).json({ message: `Method ${req.method} Not Allowed` })
  }

  // 1) Authenticate & authorize admin
  const me = await getUserFromReq(req, res)
  if (!me || me.role !== 'admin') {
    return res.status(403).json({ message: 'Forbidden: Admins only' })
  }

  await dbConnect()

  const { listingId, approve } = req.body
  if (!listingId || typeof approve !== 'boolean') {
    return res.status(400).json({ message: 'Missing or invalid parameters' })
  }

  // 2) Find the listing
  const listing = await Listing.findById(listingId)
  if (!listing) {
    return res.status(404).json({ message: 'Listing not found' })
  }

  // 3) Update its status
  listing.status = approve ? 'approved' : 'rejected'
  await listing.save()

  // 4) Audit-log the action
  await AuditLog.create({
    actor:      me._id,
    action:     approve ? 'APPROVE_LISTING' : 'REJECT_LISTING',
    targetId:   listingId,
    occurredAt: new Date(),
    details:    { ip: req.headers['x-forwarded-for'] || req.socket.remoteAddress }
  })

  // 5) Respond
  return res.status(200).json({ status: listing.status })
}
