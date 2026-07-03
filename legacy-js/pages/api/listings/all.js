import dbConnect from '@/lib/db';
import mongoose from 'mongoose';

const Listing = mongoose.models.Listing || mongoose.model(
  'Listing',
  new mongoose.Schema({
    title: String,
    category: String,
    description: String,
    price: Number,
    videoLink: String,
    images: [String],
    videos: [String],
    sellerId: { type: mongoose.Schema.Types.ObjectId, ref: 'User' },
    county: String,
    constituency: String,
    ward: String,
    town: String,
    createdAt: { type: Date, default: Date.now }
  })
);

export default async function handler(req, res) {
  await dbConnect();

  if (req.method !== 'GET') {
    return res.status(405).json({ message: 'Method not allowed' });
  }

  try {
    const page = parseInt(req.query.page || '1', 10);
    const limit = parseInt(req.query.limit || '10', 10);
    const skip = (page - 1) * limit;

    const [listings, total] = await Promise.all([
      Listing.find()
        .sort({ createdAt: -1 })
        .skip(skip)
        .limit(limit)
        .populate('sellerId', 'email fullName'),
      Listing.countDocuments()
    ]);

    res.status(200).json({
      listings,
      total,
      page,
      pages: Math.ceil(total / limit)
    });
  } catch (err) {
    console.error('Error fetching listings:', err);
    res.status(500).json({ message: 'Failed to fetch listings' });
  }
}
