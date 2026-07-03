// pages/api/listings/[id]/report.js
import dbConnect from '@/lib/db'
import Listing   from '@/models/Listing'
import { getUserFromReq } from '@/lib/auth'

export default async function handler(req, res) {
  await dbConnect()

  // only buyers can flag
  const user = await getUserFromReq(req, res)
  if (!user || user.role !== 'buyer') {
    return res.status(403).json({ message: 'Only buyers may flag listings' })
  }

  const { id } = req.query
  const listing = await Listing.findById(id)
  if (!listing) return res.status(404).json({ message: 'Listing not found' })

  if (req.method === 'POST') {
    const { reason } = req.body
    if (!reason) {
      return res.status(400).json({ message: 'Reason is required' })
    }

    // Prevent duplicate flags by same user
    const already = listing.reports.find(r => r.user.toString() === user._id.toString())
    if (already) {
      return res.status(400).json({ message: 'You have already flagged this listing' })
    }

    listing.reports.push({
      user: user._id,
      reason,
      createdAt: new Date()
    })
    await listing.save()
    return res.status(200).json({ message: 'Flag recorded' })
  }

  res.setHeader('Allow', ['POST'])
  res.status(405).end(`Method ${req.method} Not Allowed`)
}
