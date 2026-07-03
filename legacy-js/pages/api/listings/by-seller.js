import dbConnect from '@/lib/db';
import mongoose from 'mongoose';

const ListingSchema = new mongoose.Schema({
  title: String,
  category: String,
  description: String,
  price: Number,
  videoLink: String,
  images: [String],
  videos: [String],
  sellerId: { type: mongoose.Schema.Types.ObjectId, ref: 'User' },
  createdAt: { type: Date, default: Date.now }
});

const Listing = mongoose.models.Listing || mongoose.model('Listing', ListingSchema);

export default async function handler(req, res) {
  if (req.method !== 'GET') return res.status(405).json({ message: 'Method not allowed' });

  await dbConnect();
  const { sellerId } = req.query;

  if (!sellerId) return res.status(400).json({ message: 'Missing sellerId' });

  try {
    const listings = await Listing.find({ sellerId }).sort({ createdAt: -1 });
    res.status(200).json({ listings });
  } catch (err) {
    res.status(500).json({ message: 'Failed to fetch listings' });
  }
}
