// pages/api/parking.js

import dbConnect from '@/lib/db'
import ParkingFee from '@/models/ParkingFee'
import parkingFees from '@/data/parkingFees.json'

export default async function handler(req, res) {
  await dbConnect()

  if (req.method === 'POST') {
    try {
      const {
        county,
        constituency,
        ward,
        location,
        vehicleReg,
        durationHrs
      } = req.body

      // 1) Validate required fields
      if (!county || !constituency || !ward) {
        return res.status(400).json({ error: 'Missing location context' })
      }
      if (!location || !vehicleReg) {
        return res.status(400).json({ error: 'Location and vehicle registration are required' })
      }
      const hrs = parseFloat(durationHrs)
      if (isNaN(hrs) || hrs <= 0) {
        return res.status(400).json({ error: 'Invalid duration in hours' })
      }

      // 2) Look up the per‐hour rate from JSON
      const ratePerHour = parkingFees[county]
      if (typeof ratePerHour !== 'number') {
        return res.status(400).json({ error: `No parking rate defined for county "${county}"` })
      }

      // 3) Compute fee
      const feeAmount = ratePerHour * hrs

      // 4) Create new ParkingFee document
      const newRecord = await ParkingFee.create({
        county,
        location,
        vehicleReg,
        durationHrs: hrs,
        feeAmount,
        status: 'pending',
        createdBy: null  // replace with actual user ID if authenticated
      })

      return res.status(201).json({ success: true, id: newRecord._id })
    } catch (err) {
      console.error('Error saving ParkingFee:', err)
      return res.status(500).json({ error: 'Server error while saving parking fee' })
    }
  } else {
    res.setHeader('Allow', ['POST'])
    return res.status(405).json({ error: `Method ${req.method} not allowed` })
  }
}
