import csurf from 'csurf'
import cookieParser from 'cookie-parser'

// 1) Initialize csurf with cookie-based storage
const csrfProtection = csurf({
  cookie: {
    httpOnly: true,
    secure: process.env.NODE_ENV === 'production', // only over HTTPS
    sameSite: 'lax',                               
    path:     '/',
  },
})

// 2) Helper to run middleware in Next.js
function runMiddleware(req, res, fn) {
  return new Promise((resolve, reject) => {
    fn(req, res, (result) => {
      if (result instanceof Error) return reject(result)
      resolve(result)
    })
  })
}

// 3) Our wrapper: parse cookies, then apply CSRF
export async function csrf(req, res) {
  // parse cookies first
  await runMiddleware(req, res, cookieParser())
  // then generate & validate CSRF token
  await runMiddleware(req, res, csrfProtection)
}
