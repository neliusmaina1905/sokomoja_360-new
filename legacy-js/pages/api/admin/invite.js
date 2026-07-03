// pages/api/admin/invite.js

import { csrf }              from '@/lib/csrf'
import dbConnect             from '@/lib/db'
import User                  from '@/models/User'
import bcrypt                from 'bcryptjs'
import { getUserFromReq }    from '@/lib/auth'

// Enable Next.js default JSON body parsing
export const config = { api: { bodyParser: true } }

export default async function handler(req, res) {
  // 1) CSRF protection
  await csrf(req, res)

  // 2) Only allow POST
  if (req.method !== 'POST') {
    res.setHeader('Allow', ['POST'])
    return res.status(405).json({ message: `Method ${req.method} Not Allowed` })
  }

  // 3) Authenticate caller as existing admin
  const me = await getUserFromReq(req, res)
  if (!me || me.role !== 'admin') {
    return res.status(403).json({ message: 'Forbidden: Admins only' })
  }

  // 4) Validate input
  const { email, fullName, password } = req.body
  if (!email || !fullName || !password) {
    return res.status(400).json({ message: 'Missing required fields' })
  }

  // 5) Prevent duplicate email
  await dbConnect()
  if (await User.findOne({ email })) {
    return res.status(409).json({ message: 'That email is already registered.' })
  }

  // 6) Hash the new admin’s password
  const passwordHash = await bcrypt.hash(password, 10)

  // 7) Insert new admin user with emailVerified set to true
  const newAdmin = await User.create({
    email,
    password:       passwordHash,
    fullName,
    role:           'admin',
    emailVerified:  true,
  })

  // 8) Respond with the new admin’s basic info
  return res.status(201).json({
    id:       newAdmin._id,
    email:    newAdmin.email,
    fullName: newAdmin.fullName,
    role:     newAdmin.role,
  })
}
