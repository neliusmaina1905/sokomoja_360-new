// pages/api/auth/logout.js

import { csrf }            from '@/lib/csrf'
import { rateLimit }       from '@/lib/rateLimit'
import { serialize }       from 'cookie'
import { getUserFromReq }  from '@/lib/auth'          // ← import auth helper
import AuditLog            from '@/models/AuditLog'   // ← import AuditLog

// 1) Ensure Next.js body parser is enabled (needed for csurf)
export const config = { api: { bodyParser: true } }

// 2) Set up rate‐limiting: max 5 logout attempts per IP per 15 minutes
const limiter = rateLimit({
  interval:               15 * 60 * 1000,  // 15 minutes
  uniqueTokenPerInterval: 500,
})

export default async function handler(req, res) {
  // 3) CSRF check (throws if invalid/missing)
  await csrf(req, res)

  // 4) Throttle by IP
  try {
    const ip = req.headers['x-forwarded-for'] || req.socket.remoteAddress
    await limiter.check(res, 5, ip)
  } catch (err) {
    return res.status(err.status).json({ message: err.message })
  }

  // 5) Only allow POST
  if (req.method !== 'POST') {
    res.setHeader('Allow', ['POST'])
    return res.status(405).end(`Method ${req.method} Not Allowed`)
  }

  // 6) Identify user for audit log (if logged in)
  try {
    const me = await getUserFromReq(req, res)
    if (me && me._id) {
      await AuditLog.create({
        actor:      me._id,
        action:     'USER_LOGOUT',
        occurredAt: new Date(),
        details:    { email: me.email, name: me.fullName, role: me.role }
      })
    }
  } catch (logErr) {
    console.error('Failed to log logout:', logErr)
    // continue regardless of logging errors
  }

  // 7) Expire both auth cookies
  res.setHeader('Set-Cookie', [
    serialize('token', '', {
      path:     '/', 
      httpOnly: true,
      secure:   process.env.NODE_ENV === 'production',
      sameSite: 'lax',
      expires:  new Date(0),
    }),
    serialize('refreshToken', '', {
      path:     '/', 
      httpOnly: true,
      secure:   process.env.NODE_ENV === 'production',
      sameSite: 'lax',
      expires:  new Date(0),
    }),
  ])

  // 8) Respond success
  return res.status(200).json({ message: 'Logged out' })
}
