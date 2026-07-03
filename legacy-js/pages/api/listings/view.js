import dbConnect from '@/lib/db';
import Listing from '@/models/Listing';

export default async function handler(req, res) {
  if (req.method !== 'POST') {
    return res.status(405).json({ message: 'Method not allowed' });
  }

  await dbConnect();
  const { id } = req.query;

  try {
    const listing = await Listing.findById(id);
    if (!listing) return res.status(404).json({ message: 'Listing not found' });

    listing.views += 1;
    await listing.save();

    res.status(200).json({ message: 'View counted' });
  } catch (err) {
    console.error('View count error:', err);
    res.status(500).json({ message: 'Error counting view' });
  }
}
