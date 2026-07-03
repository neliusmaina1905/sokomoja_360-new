// pages/api/admin/sellers/delete.js

import dbConnect          from '@/lib/db'
import Seller             from '@/models/Seller'
import AuditLog           from '@/models/AuditLog'
import { getUserFromReq } from '@/lib/auth'

export default async function handler(req, res) {
  // 1) Only DELETE allowed
  if (req.method !== 'DELETE') {
    res.setHeader('Allow', ['DELETE'])
    return res.status(405).json({ message: 'Method not allowed' })
  }

  // 2) Admin guard
  const admin = await getUserFromReq(req, res)
  if (!admin || admin.role !== 'admin') {
    return res.status(403).json({ message: 'Forbidden: Admins only' })
  }

  // 3) Connect to DB
  await dbConnect()

  const { sellerId } = req.query  // assuming route is /api/admin/sellers/[sellerId]
  try {
    // 4) Delete the seller
    const deleted = await Seller.findByIdAndDelete(sellerId)
    if (!deleted) {
      return res.status(404).json({ message: 'Seller not found' })
    }

    // 5) Audit-log the deletion
    await AuditLog.create({
      actor:      admin._id,
      action:     'DELETE_SELLER',
      targetId:   sellerId,
      occurredAt: new Date(),
      details:    { ip: req.headers['x-forwarded-for'] || req.socket.remoteAddress }
    })

    // 6) Success response
    return res.status(200).json({ message: 'Seller deleted' })
  } catch (err) {
    console.error('Error deleting seller:', err)
    return res.status(500).json({ message: 'Failed to delete seller' })
  }
}
