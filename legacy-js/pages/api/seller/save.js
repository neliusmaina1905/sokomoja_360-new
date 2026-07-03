import dbConnect from '@/lib/db';
import mongoose from 'mongoose';

const SellerSchema = new mongoose.Schema({
  fullName: String,
  businessName: String,
  category: String,
  county: String,
  constituency: String,
  ward: String,
  town: String,
  verified: {
    type: Boolean,
    default: false
  },
  createdAt: {
    type: Date,
    default: Date.now
  }
});

const Seller = mongoose.models.Seller || mongoose.model('Seller', SellerSchema);

export default async function handler(req, res) {
  if (req.method !== 'POST') {
    return res.status(405).json({ message: 'Only POST allowed' });
  }

  try {
    await dbConnect();
    const newSeller = new Seller(req.body);
    await newSeller.save();
    res.status(200).json({ message: 'Seller profile saved successfully' });
  } catch (error) {
    console.error('Error saving seller:', error);
    res.status(500).json({ message: 'Failed to save seller profile' });
  }
}
