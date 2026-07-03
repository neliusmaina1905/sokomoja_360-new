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

  if (req.method !== 'PUT') {
    return res.status(405).json({ message: 'Method not allowed' });
  }

  const { id } = req.query;
  const updateData = req.body;

  try {
    const updated = await Listing.findByIdAndUpdate(id, updateData, { new: true });
    if (!updated) return res.status(404).json({ message: 'Listing not found' });
    res.status(200).json({ message: 'Listing updated', listing: updated });
  } catch (err) {
    res.status(500).json({ message: 'Update failed' });
  }
}
