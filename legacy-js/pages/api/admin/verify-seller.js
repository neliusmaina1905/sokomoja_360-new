// pages/api/admin/verify-seller.js

import dbConnect from '@/lib/db'
import User from '@/models/User'
import AuditLog from '@/models/AuditLog'
import { getUserFromReq } from '@/lib/auth'

export default async function handler(req, res) {
  // Only POST allowed
  if (req.method !== 'POST') {
    res.setHeader('Allow', ['POST'])
    return res.status(405).json({ message: 'Method not allowed' })
  }

  // 1) Authenticate & authorize admin
  const admin = await getUserFromReq(req, res)
  if (!admin || admin.role !== 'admin') {
    return res.status(403).json({ message: 'Forbidden: Admins only' })
  }

  const { sellerId } = req.body
  if (!sellerId) {
    return res.status(400).json({ message: 'sellerId is required' })
  }

  // 2) Connect and load the seller
  await dbConnect()
  const seller = await User.findById(sellerId)
  if (!seller || seller.role !== 'seller') {
    return res.status(404).json({ message: 'Seller not found' })
  }

  // 3) Toggle verification
  seller.verified = !seller.verified
  await seller.save()

  // 4) Audit-log the action
  try {
    await AuditLog.create({
      actor:      admin._id,
      action:     seller.verified ? 'VERIFY_SELLER' : 'UNVERIFY_SELLER',
      targetId:   sellerId,
      occurredAt: new Date(),
      details:    {
        newVerifiedState: seller.verified,
        ip: req.headers['x-forwarded-for'] || req.socket.remoteAddress
      }
    })
  } catch (logErr) {
    console.error('AuditLog error:', logErr)
  }

  // 5) Return response
  return res.status(200).json({
    message:  `Seller has been ${seller.verified ? 'verified' : 'un-verified'}.`,
    verified: seller.verified
  })
}
