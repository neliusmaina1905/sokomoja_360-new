// pages/api/admin/bulk-approve-listings.js

import dbConnect          from '@/lib/db'
import Listing            from '@/models/Listing'
import { getUserFromReq } from '@/lib/auth'
import AuditLog           from '@/models/AuditLog'

export default async function handler(req, res) {
  // 1) Only allow POST
  if (req.method !== 'POST') {
    res.setHeader('Allow', ['POST'])
    return res.status(405).json({ message: 'Method Not Allowed' })
  }

  // 2) Authenticate & authorize as admin
  const me = await getUserFromReq(req, res)
  if (!me || me.role !== 'admin') {
    return res.status(403).json({ message: 'Forbidden: Admins only' })
  }

  const { ids = [], status } = req.body
  // 3) Validate payload
  if (!Array.isArray(ids) || ids.length === 0 || typeof status !== 'string') {
    return res.status(400).json({ message: 'Invalid request body' })
  }

  try {
    await dbConnect()

    // 4) Bulk update status
    const result = await Listing.updateMany(
      { _id: { $in: ids } },
      { status }
    )
    const updatedCount = result.modifiedCount ?? result.nModified ?? 0

    // 5) Audit-log the bulk action
    await AuditLog.create({
      actor:      me._id,
      action:     'BULK_UPDATE_LISTINGS',
      targetId:   null,
      occurredAt: new Date(),
      details: {
        ids,
        newStatus: status,
        ip: req.headers['x-forwarded-for'] || req.socket.remoteAddress
      }
    })

    // 6) Respond with count
    return res.status(200).json({ updated: updatedCount })
  } catch (err) {
    console.error('Bulk approve listings error:', err)
    return res.status(500).json({ message: 'Failed to bulk update listings' })
  }
}
