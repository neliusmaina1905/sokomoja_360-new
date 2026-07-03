// pages/api/admin/sellers.js

import dbConnect        from '@/lib/db'
import User             from '@/models/User'
import AuditLog         from '@/models/AuditLog'
import { getUserFromReq } from '@/lib/auth'

export default async function handler(req, res) {
  // 1) Only GET allowed
  if (req.method !== 'GET') {
    res.setHeader('Allow', ['GET'])
    return res.status(405).json({ message: 'Only GET allowed' })
  }

  // 2) Authenticate & authorize admin
  const me = await getUserFromReq(req, res)
  if (!me || me.role !== 'admin') {
    return res.status(403).json({ message: 'Admins only' })
  }

  await dbConnect()

  // 3) Audit‐log the action
  try {
    await AuditLog.create({
      actor:      me._id,
      action:     'FETCH_ALL_SELLERS',
      targetId:   null,
      occurredAt: new Date(),
      details:    { ip: req.headers['x-forwarded-for'] || req.socket.remoteAddress }
    })
  } catch (err) {
    console.error('AuditLog error:', err)
    // let the request proceed even if logging fails
  }

  // 4) Fetch and return all sellers
  const sellers = await User.find({ role: 'seller' })
    .sort({ createdAt: -1 })
    .lean()

  return res.status(200).json({ sellers })
}
