// pages/api/listings/[id]/reviews.js
import dbConnect from '@/lib/db'
import Listing   from '@/models/Listing'
import { getUserFromReq } from '@/lib/auth'

export default async function handler(req, res) {
  await dbConnect()

  // 1) Authenticate buyer
  const user = await getUserFromReq(req, res)
  if (!user || user.role !== 'buyer') {
    return res.status(403).json({ message: 'Buyers only' })
  }

  const { id } = req.query
  const listing = await Listing.findById(id)
  if (!listing || listing.status.toLowerCase() !== 'approved') {
    return res.status(404).json({ message: 'Listing not found' })
  }

  if (req.method === 'GET') {
    // Return all reviews + average
    return res.status(200).json({
      averageRating: listing.averageRating,
      reviews: listing.reviews.map(r => ({
        ...r.toObject(),
        user: r.user.toString()
      }))
    })
  }

  if (req.method === 'POST') {
    const { rating, comment } = req.body
    const num = Number(rating)
    if (!num || num < 1 || num > 5) {
      return res.status(400).json({ message: 'Rating must be 1–5' })
    }
    // Prevent duplicate reviews by same user
    if (listing.reviews.some(r => r.user.toString() === user._id.toString())) {
      return res.status(400).json({ message: 'Already reviewed' })
    }

    // Push new review
    listing.reviews.push({
      user: user._id,
      rating: num,
      comment: comment || '',
    })

    // Recompute averageRating
    const sum = listing.reviews.reduce((s, r) => s + r.rating, 0)
    listing.averageRating = sum / listing.reviews.length

    await listing.save()

    return res.status(201).json({
      averageRating: listing.averageRating,
      reviewsCount: listing.reviews.length
    })
  }

  res.setHeader('Allow', ['GET', 'POST'])
  res.status(405).end(`Method ${req.method} Not Allowed`)
}
