import dbConnect from '@/lib/db';
import mongoose from 'mongoose';

const User = mongoose.models.User || mongoose.model(
  'User',
  new mongoose.Schema({
    fullName: String,
    email: String,
    phone: String
  })
);

export default async function handler(req, res) {
  await dbConnect();

  if (req.method !== 'GET') return res.status(405).json({ message: 'Method not allowed' });

  const { sellerId } = req.query;

  if (!sellerId) return res.status(400).json({ message: 'Missing sellerId' });

  try {
    const user = await User.findById(sellerId).select('fullName email phone');
    if (!user) return res.status(404).json({ message: 'Seller not found' });

    res.status(200).json({ seller: user });
  } catch (err) {
    res.status(500).json({ message: 'Failed to fetch seller info' });
  }
}
