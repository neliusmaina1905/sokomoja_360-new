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
    createdAt: { type: Date, default: Date.now }
  })
);

export default async function handler(req, res) {
  await dbConnect();

  if (req.method !== 'DELETE') {
    return res.status(405).json({ message: 'Method not allowed' });
  }

  const { id } = req.query;

  try {
    await Listing.findByIdAndDelete(id);
    res.status(200).json({ message: 'Deleted' });
  } catch (err) {
    console.error(err);
    res.status(500).json({ message: 'Delete failed' });
  }
}
