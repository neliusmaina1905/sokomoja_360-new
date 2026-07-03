// pages/api/listings/all.js

import dbConnect from '@/lib/db'
import Listing from '@/models/Listing'
import { getUserFromReq } from '@/lib/auth'

export default async function handler(req, res) {
  if (req.method !== 'GET') {
    res.setHeader('Allow', ['GET'])
    return res.status(405).json({ message: 'Method not allowed' })
  }

  // only admins may fetch all listings
  const admin = await getUserFromReq(req, res)
  if (!admin || admin.role !== 'admin') {
    return res.status(403).json({ message: 'Forbidden' })
  }

  try {
    await dbConnect()
    const listings = await Listing.find().lean()
    return res.status(200).json({ listings })
  } catch (err) {
    console.error('Error fetching listings:', err)
    return res.status(500).json({ message: 'Failed to load listings' })
  }
}
