// pages/api/admin/sellers/verify.js

import dbConnect          from '@/lib/db'
import Seller             from '@/models/Seller'
import AuditLog           from '@/models/AuditLog'
import { getUserFromReq } from '@/lib/auth'

export default async function handler(req, res) {
  // 1) Only PATCH allowed
  if (req.method !== 'PATCH') {
    res.setHeader('Allow', ['PATCH'])
    return res.status(405).json({ message: 'Method not allowed' })
  }

  // 2) Admin guard
  const admin = await getUserFromReq(req, res)
  if (!admin || admin.role !== 'admin') {
    return res.status(403).json({ message: 'Forbidden: Admins only' })
  }

  // 3) Connect to DB
  await dbConnect()

  const { id: sellerId } = req.query
  try {
    // 4) Mark seller as verified
    const seller = await Seller.findByIdAndUpdate(
      sellerId,
      { verified: true },
      { new: true }
    )
    if (!seller) {
      return res.status(404).json({ message: 'Seller not found' })
    }

    // 5) Audit‐log the verification
    await AuditLog.create({
      actor:      admin._id,
      action:     'VERIFY_SELLER',
      targetId:   sellerId,
      occurredAt: new Date(),
      details:    {
        ip: req.headers['x-forwarded-for'] || req.socket.remoteAddress
      }
    })

    // 6) Success
    return res.status(200).json({ message: 'Seller verified', seller })
  } catch (err) {
    console.error('Error verifying seller:', err)
    return res.status(500).json({ message: 'Failed to verify seller' })
  }
}
