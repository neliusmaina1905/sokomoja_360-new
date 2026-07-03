// pages/api/seller/listings/[id].js

import dbConnect from '@/lib/db';
import Listing from '@/models/Listing';
import { getUserFromReq } from '@/lib/auth';

export default async function handler(req, res) {
  const {
    query: { id },
    method,
  } = req;

  // 1) Authenticate & authorize seller
  const user = await getUserFromReq(req, res);
  if (!user || user.role !== 'seller') {
    return res.status(403).json({ message: 'Forbidden' });
  }

  // 2) Connect to database
  await dbConnect();

  // 3) Look up the listing
  const listing = await Listing.findById(id);
  if (!listing) {
    return res.status(404).json({ message: 'Listing not found' });
  }

  // 4) Ensure the seller owns it
  if (listing.seller.toString() !== user._id.toString()) {
    return res.status(403).json({ message: 'Not your listing' });
  }

  switch (method) {
    case 'GET':
      return res.status(200).json(listing);

    case 'PUT': {
      const data = req.body;

      // 0) Archiving: store previous status, then mark 'Archived'
      if (data.status === 'Archived') {
        listing.previousStatus = listing.status;
        listing.status = 'Archived';
      }
      // 1) Unarchiving: restore the stored previous status
      else if (data.restorePrevious) {
        listing.status = listing.previousStatus || 'Pending';
        listing.previousStatus = null;
      }
      // 2) Any other direct status override
      else if (data.status !== undefined) {
        listing.status = data.status;
      }

      // 3) Map the other fields back to the listing
      if (data.nearbyTown !== undefined) listing.location.town = data.nearbyTown;
      if (data.title !== undefined) listing.title = data.title;
      if (data.description !== undefined) listing.description = data.description;
      if (data.priceMin !== undefined) listing.price = parseFloat(data.priceMin);
      if (data.priceMax !== undefined) listing.price = parseFloat(data.priceMax);
      if (data.categoryGroup !== undefined) listing.categoryGroup = data.categoryGroup;
      if (data.category !== undefined) listing.category = data.category;
      if (data.subcategory !== undefined) listing.subcategory = data.subcategory;
      if (data.subsubcategory !== undefined) listing.subsubcategory = data.subsubcategory;
      if (data.county !== undefined) listing.location.county = data.county;
      if (data.constituency !== undefined) listing.location.constituency = data.constituency;
      if (data.ward !== undefined) listing.location.ward = data.ward;
      if (data.externalVideoLink !== undefined) {
        listing.videoUrl = data.externalVideoLink;
      }

      listing.updatedAt = new Date();
      await listing.save();
      return res.status(200).json(listing);
    }

    case 'DELETE':
      await listing.deleteOne();
      return res.status(204).end();

    default:
      res.setHeader('Allow', ['GET', 'PUT', 'DELETE']);
      return res.status(405).end(`Method ${method} Not Allowed`);
  }
}
