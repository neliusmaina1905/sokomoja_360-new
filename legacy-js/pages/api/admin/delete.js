// pages/api/listings/delete.js

import dbConnect          from '@/lib/db'
import Listing            from '@/models/Listing'
import { getUserFromReq } from '@/lib/auth'
import AuditLog           from '@/models/AuditLog'

export default async function handler(req, res) {
  // Only allow DELETE
  if (req.method !== 'DELETE') {
    res.setHeader('Allow', ['DELETE'])
    return res.status(405).json({ message: 'Method not allowed' })
  }

  // Authenticate & authorize as admin
  const me = await getUserFromReq(req, res)
  if (!me || me.role !== 'admin') {
    return res.status(403).json({ message: 'Forbidden: Admins only' })
  }

  const { id } = req.query
  if (!id) {
    return res.status(400).json({ message: 'Listing id is required' })
  }

  try {
    await dbConnect()

    // Perform deletion
    const deleted = await Listing.findByIdAndDelete(id)
    if (!deleted) {
      return res.status(404).json({ message: 'Listing not found' })
    }

    // Audit-log the action
    await AuditLog.create({
      actor:      me._id,
      action:     'DELETE_LISTING',
      targetId:   id,
      occurredAt: new Date(),
      details:    {
        ip: req.headers['x-forwarded-for'] || req.socket.remoteAddress
      }
    })

    // 204 No Content on success
    return res.status(204).end()
  } catch (err) {
    console.error('Error deleting listing:', err)
    return res.status(500).json({ message: 'Failed to delete listing' })
  }
}
