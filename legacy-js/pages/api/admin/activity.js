// pages/api/admin/activity.js

import dbConnect          from '@/lib/db'
import { getUserFromReq } from '@/lib/auth'
import AuditLog           from '@/models/AuditLog'
import User               from '@/models/User'

export default async function handler(req, res) {
  // Only allow GET
  if (req.method !== 'GET') {
    res.setHeader('Allow', ['GET'])
    return res.status(405).json({ message: 'Method Not Allowed' })
  }

  try {
    // 1) Authenticate & authorize
    const me = await getUserFromReq(req, res)
    if (!me || me.role !== 'admin') {
      return res.status(401).json({ message: 'Admins only' })
    }

    // 2) Connect to DB
    await dbConnect()

    // 3) Fetch recent audit events
    const events = await AuditLog.find({
      action: { 
        $in: [
          'USER_SIGNUP',
          'USER_LOGIN',
          'LISTING_CREATED',
          'LISTING_DELETED',
          'LISTING_VIEWED'
        ]
      }
    })
      .sort({ occurredAt: -1 })
      .limit(50)
      .populate({ path: 'actor', select: 'email fullName' })
      .lean()

    // 4) Format for client
    const recentActivities = events.map(evt => ({
      occurredAt: evt.occurredAt,
      action:     evt.action,
      actorEmail: evt.actor?.email || evt.details?.email || 'anonymous',
      actorName:  evt.actor?.fullName || evt.details?.name || 'Guest',
      targetId:   evt.targetId || null,
    }))

    // 5) Return JSON
    return res.status(200).json({ recentActivities })

  } catch (err) {
    console.error('[/api/admin/activity] error:', err)
    return res.status(500).json({ message: 'Internal server error' })
  }
}
