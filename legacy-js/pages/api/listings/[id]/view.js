// pages/api/listings/[id]/view.js

import dbConnect from '@/lib/db'
import Listing from '@/models/Listing'

export default async function handler(req, res) {
  // 1) Only allow POST
  if (req.method !== 'POST') {
    res.setHeader('Allow', ['POST'])
    return res.status(405).end(`Method ${req.method} Not Allowed`)
  }

  // 2) Connect to the database
  await dbConnect()

  const { id } = req.query

  // 3) Atomically increment the views counter
  const result = await Listing.findByIdAndUpdate(
    id,
    { $inc: { views: 1 } },
    { new: true, select: 'views' }
  )

  // 4) Handle not-found
  if (!result) {
    return res.status(404).json({ message: 'Listing not found' })
  }

  // 5) Return the updated views count
  return res.status(200).json({ views: result.views })
}
