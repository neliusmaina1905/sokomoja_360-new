// pages/api/csrf-token.js

import { csrf } from '@/lib/csrf'

export default async function handler(req, res) {
  // run cookieParser + csurf
  await csrf(req, res)

  // now req.csrfToken() is available
  return res.status(200).json({
    csrfToken: req.csrfToken(),
  })
}
