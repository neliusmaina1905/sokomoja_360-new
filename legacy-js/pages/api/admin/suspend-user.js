// pages/api/admin/suspend-user.js

import dbConnect from '@/lib/db'
import suspendUserAndNotify from '@/lib/auth'  // default export
import { getUserFromReq } from '@/lib/auth'    // named export

export default async function handler(req, res) {
  if (req.method !== 'POST') {
    res.setHeader('Allow', ['POST'])
    return res.status(405).json({ message: `Method ${req.method} Not Allowed` })
  }

  // Authenticate admin
  const admin = await getUserFromReq(req, res)
  if (!admin || admin.role !== 'admin') {
    return res.status(403).json({ message: 'Admins only' })
  }

  const { userId } = req.body
  if (!userId) {
    return res.status(400).json({ message: 'Missing userId' })
  }

  // Ensure DB is connected (suspendUserAndNotify also does this, but safe to call)
  await dbConnect()

  try {
    await suspendUserAndNotify(userId)
    return res.status(200).json({ success: true, message: 'User suspension toggled and notified' })
  } catch (err) {
    console.error('Error suspending user:', err)
    return res.status(500).json({ error: err.message || 'Internal Server Error' })
  }
}
