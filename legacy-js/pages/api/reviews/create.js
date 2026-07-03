import dbConnect from '@/lib/db';
import Review from '@/models/Review';
import { rateLimit } from '@/lib/rateLimit';

const limiter = rateLimit({
  interval: 60 * 1000, // 1 minute
  uniqueTokenPerInterval: 500
});

export default async function handler(req, res) {
  // ✅ Rate limiting
  try {
    const ip = req.headers['x-forwarded-for'] || req.socket.remoteAddress;
    await limiter.check(res, 5, ip); // Max 5 requests per minute per IP
  } catch (err) {
    return res.status(err.status).json({ message: err.message });
  }

  // ✅ Method check
  if (req.method !== 'POST') {
    return res.status(405).json({ message: 'Method not allowed' });
  }

  try {
    await dbConnect();
    const { sellerId, userId, rating, comment } = req.body;

    // ✅ Validate required fields
    if (!sellerId || !userId || !rating) {
      return res.status(400).json({ message: 'Missing required fields' });
    }

    // ✅ Save review
    const review = new Review({
      sellerId,
      userId,
      rating,
      comment
    });

    await review.save();
    res.status(201).json({ message: 'Review submitted successfully' });
  } catch (err) {
    console.error('Review submission error:', err);
    res.status(500).json({ message: 'Failed to submit review' });
  }
}
