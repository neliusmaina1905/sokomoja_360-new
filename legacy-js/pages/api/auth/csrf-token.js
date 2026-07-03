// pages/api/auth/csrf-token.js

import { csrf } from '@/lib/csrf'

// Wrap your handler with the csrf middleware so req.csrfToken() is available
export default csrf((req, res) => {
  // send back the token for your client to include on subsequent POSTs
  return res.status(200).json({
    csrfToken: req.csrfToken()
  })
})
