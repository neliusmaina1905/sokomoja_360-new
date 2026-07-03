// pages/api/admin/verifications/index.js

import dbConnect          from '@/lib/db'
import User               from '@/models/User'
import AuditLog           from '@/models/AuditLog'
import { getUserFromReq } from '@/lib/auth'

export default async function handler(req, res) {
  // 1) Only allow GET
  if (req.method !== 'GET') {
    res.setHeader('Allow', ['GET'])
    return res.status(405).json({ message: `Method ${req.method} Not Allowed` })
  }

  // 2) Admin guard
  const admin = await getUserFromReq(req, res)
  if (!admin || admin.role !== 'admin') {
    return res.status(403).json({ message: 'Forbidden: Admins only' })
  }

  // 3) Connect DB
  await dbConnect()

  // 4) Fetch all pending verifications from User.verification sub-document
  const pending = await User.find(
    { 'verification.status': 'pending' },
    'fullName businessName verification.submittedAt verification.docType verification.frontUrl verification.backUrl'
  ).lean()

  // 5) Audit‐log the fetch
  await AuditLog.create({
    actor:      admin._id,
    action:     'FETCH_PENDING_VERIFICATIONS',
    targetId:   null,
    occurredAt: new Date(),
    details:    {
      count: pending.length,
      ip:    req.headers['x-forwarded-for'] || req.socket.remoteAddress
    }
  })

  // 6) Return the array itself so the front-end can map over it directly
  return res.status(200).json(pending)
}
