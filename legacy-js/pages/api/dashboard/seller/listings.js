// pages/api/dashboard/seller/listings.js

import dbConnect from '@/lib/db'
import Listing   from '@/models/Listing'
import { getUserFromReq } from '@/lib/auth'

export default async function handler(req, res) {
  // 1) Only allow GET
  if (req.method !== 'GET') {
    res.setHeader('Allow', ['GET'])
    return res.status(405).json({ message: 'Method Not Allowed' })
  }

  // 2) Authenticate & authorize seller
  const user = await getUserFromReq(req, res)
  if (!user || user.role !== 'seller') {
    return res.status(403).json({ message: 'Forbidden: Sellers only' })
  }

  // 3) Connect to DB
  await dbConnect()

  try {
    // 4) Fetch this seller's listings, projecting title, status & views
    const listings = await Listing
      .find({ seller: user.userId })
      .select('title status views')
      .sort({ createdAt: -1 })
      .lean()

    // 5) Sanitize output
    const sanitized = listings.map(l => ({
      _id:    l._id.toString(),
      title:  l.title,
      status: l.status,
      views:  l.views ?? 0,
    }))

    return res.status(200).json({ listings: sanitized })
  } catch (err) {
    console.error('Error loading seller listings:', err)
    return res.status(500).json({ message: 'Failed to load listings' })
  }
}
