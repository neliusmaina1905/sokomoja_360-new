// pages/api/account/delete-request.js

import { csrf }            from '@/lib/csrf'
import dbConnect           from '@/lib/db'
import User                from '@/models/User'
import { getUserFromReq }  from '@/lib/auth'

// Enable JSON body parsing
export const config = { api: { bodyParser: true } }

export default async function handler(req, res) {
  try {
    // 1) CSRF protection
    await csrf(req, res)

    // 2) Only allow POST
    if (req.method !== 'POST') {
      res.setHeader('Allow', ['POST'])
      return res.status(405).json({ message: `Method ${req.method} Not Allowed` })
    }

    // 3) Must be authenticated
    const user = await getUserFromReq(req, res)
    if (!user) {
      return res.status(401).json({ message: 'Not authenticated' })
    }

    // 4) Mark account as requested for deletion
    await dbConnect()
    user.deletionRequestedAt = new Date()
    await user.save()

    // 5) Response
    return res.status(200).json({ message: 'Your account deletion request has been received.' })
  } catch (err) {
    console.error('Delete-request API error:', err)
    return res.status(500).json({ message: err.message || 'Internal Server Error' })
  }
}
