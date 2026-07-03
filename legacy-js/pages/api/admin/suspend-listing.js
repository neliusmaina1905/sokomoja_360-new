// pages/api/admin/suspend-listing.js

import dbConnect          from '@/lib/db'
import Listing            from '@/models/Listing'
import AuditLog           from '@/models/AuditLog'
import { getUserFromReq } from '@/lib/auth'

export default async function handler(req, res) {
  // Only POST allowed
  if (req.method !== 'POST') {
    res.setHeader('Allow', ['POST'])
    return res.status(405).json({ message: 'Method Not Allowed' })
  }

  // 1) Authenticate & authorize admin
  const admin = await getUserFromReq(req, res)
  if (!admin || admin.role !== 'admin') {
    return res.status(403).json({ message: 'Forbidden: Admins only' })
  }

  // 2) Parse + validate payload
  const { listingId, suspend } = req.body
  if (!listingId || typeof suspend !== 'boolean') {
    return res
      .status(400)
      .json({ message: 'listingId and suspend flag are required' })
  }

  await dbConnect()

  // 3) Lookup listing
  const listing = await Listing.findById(listingId)
  if (!listing) {
    return res.status(404).json({ message: 'Listing not found' })
  }

  // 4) Toggle suspension
  listing.status = suspend ? 'Suspended' : 'Pending'
  await listing.save()

  // 5) Audit-log the action
  try {
    await AuditLog.create({
      actor:      admin._id,
      action:     suspend ? 'SUSPEND_LISTING' : 'UNSUSPEND_LISTING',
      targetId:   listingId,
      occurredAt: new Date(),
      details:    {
        ip:      req.headers['x-forwarded-for'] || req.socket.remoteAddress,
        previousStatus: suspend ? listing.previousStatus || 'Unknown' : 'Suspended'
      }
    })
  } catch (err) {
    console.error('AuditLog error:', err)
  }

  // 6) Respond
  return res.status(200).json({ status: listing.status })
}
