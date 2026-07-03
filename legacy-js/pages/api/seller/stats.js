import dbConnect from '@/lib/db';
import Listing from '@/models/Listing';
import Message from '@/models/Message';

export default async function handler(req, res) {
  if (req.method !== 'GET') {
    return res.status(405).json({ message: 'Method not allowed' });
  }

  try {
    await dbConnect();

    const { sellerId } = req.query;
    if (!sellerId) return res.status(400).json({ message: 'Missing sellerId' });

    const listingCount = await Listing.countDocuments({ sellerId });
    const totalViews = await Listing.aggregate([
      { $match: { sellerId } },
      { $group: { _id: null, views: { $sum: '$views' } } }
    ]);

    const messageCount = await Message.countDocuments({ receiverId: sellerId });

    // Optional sales metric:
    const salesCount = await Order.countDocuments({ sellerId });

    res.status(200).json({
      listings: listingCount,
      views: totalViews[0]?.views || 0,
      messages: messageCount,
      sales: salesCount || 0
    });
  } catch (err) {
    console.error('Seller stats error:', err);
    res.status(500).json({ message: 'Failed to fetch stats' });
  }
}
