// pages/api/admin/bulk-verify-sellers.js

import dbConnect          from '@/lib/db'
import User               from '@/models/User'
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

  // 3) Parse and validate body
  const { ids = [], action } = req.body
  if (
    !Array.isArray(ids) ||
    ids.length === 0 ||
    !['verify', 'suspend'].includes(action)
  ) {
    return res.status(400).json({ message: 'Invalid request payload' })
  }

  try {
    // 4) Connect & perform bulk update
    await dbConnect()
    const update =
      action === 'verify'
        ? { verified: true }
        : { suspended: true }

    const result = await User.updateMany(
      { _id: { $in: ids } },
      { $set: update }
    )
    const modifiedCount = result.modifiedCount ?? result.nModified ?? 0

    // 5) Audit-log the action
    await AuditLog.create({
      actor:      me._id,
      action:     action === 'verify' ? 'BULK_VERIFY_SELLERS' : 'BULK_SUSPEND_SELLERS',
      targetId:   null,
      occurredAt: new Date(),
      details: {
        ids,
        update,
        ip: req.headers['x-forwarded-for'] || req.socket.remoteAddress
      }
    })

    // 6) Respond
    return res.status(200).json({ success: true, modifiedCount })
  } catch (err) {
    console.error('Bulk verify/suspend sellers error:', err)
    return res
      .status(500)
      .json({ message: 'Failed to update sellers' })
  }
}
