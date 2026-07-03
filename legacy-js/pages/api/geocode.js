// pages/api/geocode.js

export default async function handler(req, res) {
  const { lat, lon } = req.query
  if (!lat || !lon) {
    return res.status(400).json({ error: 'Missing lat or lon parameter' })
  }

  // Make sure you set GOOGLE_MAPS_API_KEY in Vercel’s env settings
  const googleKey = process.env.GOOGLE_MAPS_API_KEY
  if (!googleKey) {
    console.error('Missing GOOGLE_MAPS_API_KEY environment variable')
    return res.status(500).json({ error: 'API key not configured' })
  }

  try {
    // Google’s reverse‐geocoding URL:
    // - latlng=…  
    // - key=your API key  
    const endpoint = `https://maps.googleapis.com/maps/api/geocode/json?latlng=${lat},${lon}&key=${googleKey}`

    // Server‐side fetch → no CORS problems
    const apiRes = await fetch(endpoint)
    if (!apiRes.ok) {
      console.error('Google Geocode responded with status', apiRes.status, apiRes.statusText)
      return res
        .status(apiRes.status)
        .json({ error: `Google Geocode returned ${apiRes.status}` })
    }

    const data = await apiRes.json()
    return res.status(200).json(data)
  } catch (err) {
    console.error('Error fetching Google Geocode:', err)
    return res.status(500).json({ error: 'Server error during geocoding' })
  }
}
