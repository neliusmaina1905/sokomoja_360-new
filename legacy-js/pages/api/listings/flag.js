import dbConnect from '@/lib/db';
import Listing from '@/models/Listing';

export default async function handler(req, res) {
  if (req.method !== 'POST') return res.status(405).json({ message: 'Method not allowed' });

  await dbConnect();

  const { id, reason } = req.body;

  if (!id || !reason) return res.status(400).json({ message: 'Missing listing ID or reason' });

  try {
    await Listing.findByIdAndUpdate(id, {
      flagged: true,
      flagReason: reason
    });

    res.status(200).json({ message: 'Listing flagged successfully' });
  } catch (err) {
    console.error('Flag error:', err);
    res.status(500).json({ message: 'Failed to flag listing' });
  }
}
