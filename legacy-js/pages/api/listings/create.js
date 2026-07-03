// pages/api/listings/create.js

import dbConnect from '@/lib/db';
import Listing from '@/models/Listing';
import { csrf } from '@/lib/csrf';

async function handler(req, res) {
  if (req.method !== 'POST') {
    return res.status(405).json({ message: 'Method not allowed' });
  }

  try {
    await dbConnect();

    const {
      title,
      category,
      description,
      price,
      videoLink,
      images = [],
      videos = [],
      sellerId
    } = req.body;

    if (!sellerId) {
      return res.status(400).json({ message: 'Missing sellerId' });
    }

    const newListing = new Listing({
      title,
      category,
      description,
      price,
      videoLink,
      images,
      videos,
      seller: sellerId
    });

    await newListing.save();

    res.status(200).json({ message: 'Listing saved successfully' });
  } catch (error) {
    console.error('Error saving listing:', error);
    res.status(500).json({ message: 'Failed to save listing' });
  }
}

export default async function protectedHandler(req, res) {
  // 1) run CSRF protection
  await csrf(req, res);
  // 2) proceed to handler logic
  return handler(req, res);
}
