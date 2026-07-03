// pages/api/videos/index.js

import dbConnect from '@/lib/db'       // ← updated import
import Video from '@/models/Video'

export default async function handler(req, res) {
  await dbConnect()

  if (req.method === 'GET') {
    try {
      const limit = parseInt(req.query.limit, 10) || 10
      const videos = await Video.find()
        .sort({ createdAt: -1 })
        .limit(limit)
        .lean()

      return res.status(200).json({ data: videos })
    } catch (err) {
      console.error('Error fetching videos:', err)
      return res.status(500).json({ error: 'Server error fetching videos.' })
    }
  }

  res.setHeader('Allow', ['GET'])
  res.status(405).end(`Method ${req.method} Not Allowed`)
}
