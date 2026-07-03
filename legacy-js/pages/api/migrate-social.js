// pages/api/migrate-social.js

import dbConnect from '@/lib/db'
import User from '@/models/User'

export default async function handler(req, res) {
  // 1) Secret check
  const secret = req.query.secret
  if (!secret || secret !== process.env.MIGRATE_SOCIAL_SECRET) {
    return res.status(403).json({ message: 'Forbidden' })
  }

  // 2) Connect to the database
  try {
    await dbConnect()
  } catch (err) {
    console.error('DB_CONNECT_ERROR:', err)
    return res
      .status(500)
      .json({ message: 'Failed to connect to database', error: err.message })
  }

  // 3) Load all sellers
  let sellers
  try {
    sellers = await User.find({ role: 'seller' })
  } catch (err) {
    console.error('FIND_SELLERS_ERROR:', err)
    return res
      .status(500)
      .json({ message: 'Failed to query sellers', error: err.message })
  }

  if (!sellers.length) {
    return res.status(200).json({ message: 'No sellers to migrate' })
  }

  // 4) Backfill each one
  let successCount = 0
  for (const u of sellers) {
    try {
      u.socialMedia = {
        facebook:  u.facebook  || '',
        instagram: u.instagram || '',
        twitter:   u.twitter   || '',
        linkedin:  u.linkedin  || '',
        youtube:   u.youtube   || '',
        tiktok:    u.tiktok    || '',
        website:   u.website   || '',
      }
      await u.save()
      successCount++
    } catch (err) {
      console.error(`SAVE_ERROR [${u._id}]:`, err)
      // continue with next seller
    }
  }

  // 5) Finish
  return res
    .status(200)
    .json({
      message:       `Backfilled socialMedia for ${successCount} of ${sellers.length} sellers.`,
      failedCount:   sellers.length - successCount
    })
}
