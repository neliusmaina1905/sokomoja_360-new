// lib/sendEmail.js

import axios from 'axios'
import FormData from 'form-data'

/**
 * sendEmail({ to, subject, html, text })
 *
 * Uses Infobip Email API v2 (multipart/form-data).
 * Requires INFOBIP_API_KEY and INFOBIP_BASE_URL in .env.local.
 */
export default async function sendEmail({ to, subject, html, text }) {
  const API_KEY  = process.env.INFOBIP_API_KEY
  const BASE_URL = process.env.INFOBIP_BASE_URL

  if (!API_KEY || !BASE_URL) {
    throw new Error(
      'Missing Infobip configuration. ' +
      'Please set INFOBIP_API_KEY and INFOBIP_BASE_URL in your .env.local.'
    )
  }

  // Build the form‐data body
  const form = new FormData()
  form.append('from',    'SokoMoja360 <no-reply@sokomoja360.co.ke>')
  form.append('to',      to)                    // single recipient
  form.append('subject', subject)
  form.append('text',    text || '')            // optional plain text
  form.append('html',    html)                  // HTML body

  const url = `https://${BASE_URL}/email/2/send`

  // Post as multipart/form-data
  const response = await axios.post(url, form, {
    headers: {
      Authorization: `App ${API_KEY}`,
      ...form.getHeaders()    // includes Content-Type: multipart/form-data; boundary=…
    }
  })

  if (response.status !== 200 && response.status !== 201) {
    console.error('❌ Infobip failed body:', response.data)
    throw new Error(`Infobip Error ${response.status}`)
  }

  console.log('✅ Infobip email sent:', response.data)
  return response.data
}
