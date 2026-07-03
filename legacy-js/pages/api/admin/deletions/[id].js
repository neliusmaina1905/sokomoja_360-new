import { csrf }           from '@/lib/csrf'
import dbConnect          from '@/lib/db'
import User               from '@/models/User'
import { getUserFromReq } from '@/lib/auth'

export default async function handler(req, res) {
  await csrf(req, res)
  if (req.method !== 'DELETE') {
    res.setHeader('Allow', ['DELETE'])
    return res.status(405).json({ message: 'Method not allowed' })
  }
  const me = await getUserFromReq(req, res)
  if (!me || me.role !== 'admin') {
    return res.status(403).json({ message: 'Admins only' })
  }

  const { id } = req.query
  await dbConnect()

  // 1) You can archive instead of truly deleting if you prefer
  await User.findByIdAndDelete(id)

  // 2) Optionally remove or anonymize related data here
  // e.g. Listing.deleteMany({ seller: id })

  res.status(200).json({ message: 'Account deleted' })
}
