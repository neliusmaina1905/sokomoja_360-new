import { csrf }           from '@/lib/csrf'
import dbConnect          from '@/lib/db'
import User               from '@/models/User'
import { getUserFromReq } from '@/lib/auth'

export default async function handler(req, res) {
  await csrf(req, res)
  if (req.method !== 'GET') {
    res.setHeader('Allow', ['GET'])
    return res.status(405).json({ message: 'Method not allowed' })
  }
  const me = await getUserFromReq(req, res)
  if (!me || me.role !== 'admin') {
    return res.status(403).json({ message: 'Admins only' })
  }

  await dbConnect()
  const users = await User.find({ deletionRequestedAt: { $exists: true } })
    .select('email deletionRequestedAt')
    .lean()

  res.status(200).json({
    requests: users.map(u => ({
      id: u._id,
      email: u.email,
      deletionRequestedAt: u.deletionRequestedAt
    }))
  })
}
