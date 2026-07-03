import dbConnect from '@/lib/db';
import Review from '@/models/Review';

export default async function handler(req, res) {
  if (req.method !== 'GET') {
    return res.status(405).json({ message: 'Method not allowed' });
  }

  try {
    await dbConnect();
    const { sellerId } = req.query;

    if (!sellerId) {
      return res.status(400).json({ message: 'Missing sellerId' });
    }

    const reviews = await Review.find({ sellerId })
      .sort({ createdAt: -1 })
      .populate('userId', 'email');

    res.status(200).json({ reviews });
  } catch (err) {
    console.error('Fetching reviews failed:', err);
    res.status(500).json({ message: 'Failed to fetch reviews' });
  }
}
