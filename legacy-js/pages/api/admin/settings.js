// pages/api/admin/settings.js

import dbConnect          from '@/lib/db'
import SiteConfig         from '@/models/SiteConfig'
import AuditLog           from '@/models/AuditLog'
import { getUserFromReq } from '@/lib/auth'

export default async function handler(req, res) {
  // 1) Authenticate & authorize admin
  const me = await getUserFromReq(req, res)
  if (!me || me.role !== 'admin') {
    return res.status(403).json({ message: 'Forbidden: Admins only' })
  }

  // 2) Connect to DB
  await dbConnect()

  // 3a) GET current config
  if (req.method === 'GET') {
    // Audit‐log
    try {
      await AuditLog.create({
        actor:      me._id,
        action:     'FETCH_SITE_CONFIG',
        targetId:   null,
        occurredAt: new Date(),
        details:    { ip: req.headers['x-forwarded-for'] || req.socket.remoteAddress }
      })
    } catch (err) {
      console.error('AuditLog error:', err)
    }

    const cfg = (await SiteConfig.findOne()) || new SiteConfig()
    return res.status(200).json(cfg)
  }

  // 3b) PUT updates
  if (req.method === 'PUT') {
    const updates = req.body

    // Audit‐log
    try {
      await AuditLog.create({
        actor:      me._id,
        action:     'UPDATE_SITE_CONFIG',
        targetId:   null,
        occurredAt: new Date(),
        details:    { ip: req.headers['x-forwarded-for'] || req.socket.remoteAddress, updates }
      })
    } catch (err) {
      console.error('AuditLog error:', err)
    }

    const cfg = await SiteConfig.findOneAndUpdate(
      {},
      updates,
      { upsert: true, new: true, runValidators: true }
    )
    return res.status(200).json(cfg)
  }

  // 4) Method not allowed
  res.setHeader('Allow', ['GET', 'PUT'])
  return res.status(405).end(`Method ${req.method} Not Allowed`)
}
