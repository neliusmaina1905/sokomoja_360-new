import dbConnect from '@/lib/db';
import Listing from '@/models/Listing';
import { rateLimit } from '@/lib/rateLimit';

const limiter = rateLimit({
  interval: 60 * 1000, // 1 minute
  uniqueTokenPerInterval: 500
});

export default async function handler(req, res) {
  // ✅ Enforce rate limiting by IP address
  try {
    const ip = req.headers['x-forwarded-for'] || req.socket.remoteAddress;
    await limiter.check(res, 3, ip); // Max 3 reports per minute per IP
  } catch (err) {
    return res.status(err.status).json({ message: err.message });
  }

  // ✅ Only accept POST
  if (req.method !== 'POST') {
    return res.status(405).json({ message: 'Method not allowed' });
  }

  const { listingId, reason, reportedBy } = req.body;

  // ✅ Validate required fields
  if (!listingId || !reason || !reportedBy) {
    return res.status(400).json({ message: 'Missing required fields' });
  }

  try {
    await dbConnect();

    const listing = await Listing.findById(listingId);
    if (!listing) {
      return res.status(404).json({ message: 'Listing not found' });
    }

    // ✅ Save the report
    listing.reports.push({ reason, reportedBy });
    await listing.save();

    return res.status(200).json({ message: 'Report submitted successfully' });
  } catch (err) {
    console.error('Error reporting listing:', err);
    return res.status(500).json({ message: 'Server error while reporting listing' });
  }
}
